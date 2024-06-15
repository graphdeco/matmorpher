#include <numeric>
#include <utility>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <math.h>
#include <functional>

#include "Gaussianize.hpp"
#include "Maths/CDF.hpp"
#include "ComputeShader.hpp"
#include "Utils/Common.hpp"


static const GLsizei hist_width = 256;
static const GLsizei hist_height = 3;
static const GLsizei cdf_width = 4096;

//
// https://bulldozer00.blog/2016/05/10/linear-interpolation-in-c/
//
class Interpolator {
public:
    //On construction, we take in a vector of data point pairs
    //that represent the line we will use to interpolate
    Interpolator(const std::vector<std::pair<double, double>>& points) : _points(points)
    {
        //Defensive programming. Assume the caller has not sorted the table in
        //in ascending order
        std::sort(_points.begin(), _points.end());

        //Ensure that no 2 adjacent x values are equal,
        //lest we try to divide by zero when we interpolate.
        const double EPSILON{ 1.0E-8 };
        for (std::size_t i = 1; i < _points.size(); ++i) {
            double deltaX{ std::abs(_points[i].first - _points[i - 1].first) };
            if (deltaX < EPSILON) {
                std::string err{ "Potential Divide By Zero: Points " +
                  std::to_string(i - 1) + " And " +
                  std::to_string(i) + " Are Too Close In Value" };
                throw std::range_error(err);
            }
        }
    }

    //Computes the corresponding Y value 
    //for X using linear interpolation
    double find_value(double x) const {
        //Define a lambda that returns true if the x value
        //of a point pair is < the caller's x value
        auto lessThan =
            [](const std::pair<double, double>& point, double x)
        {return point.first < x; };

        //Find the first table entry whose value is >= caller's x value
        auto iter =
            std::lower_bound(_points.cbegin(), _points.cend(), x, lessThan);

        //If the caller's X value is greater than the largest
        //X value in the table, we can't interpolate.
        if (iter == _points.cend()) {
            return (_points.cend() - 1)->second;
        }

        //If the caller's X value is less than the smallest X value in the table,
        //we can't interpolate.
        if (iter == _points.cbegin() && x <= _points.cbegin()->first) {
            return _points.cbegin()->second;
        }

        //We can interpolate!
        double upperX{ iter->first };
        double upperY{ iter->second };
        double lowerX{ (iter - 1)->first };
        double lowerY{ (iter - 1)->second };

        double deltaY{ upperY - lowerY };
        double deltaX{ upperX - lowerX };

        return lowerY + ((x - lowerX) / deltaX) * deltaY;
    }

private:
    //Our container of (x,y) data points
    //std::pair::<double, double>.first = x value
    //std::pair::<double, double>.second = y value
    std::vector<std::pair<double, double>> _points;
};


static void resample_CDF(const std::vector<double>& cdf, std::vector<double>& resampled)
{
    size_t orig_size = cdf.size();
    size_t new_size = resampled.size();
    std::vector<std::pair<double, double>> points(orig_size);
    for (unsigned int i = 0; i < orig_size; i++)
        points[i] = std::pair<double, double>(double(i) / double(orig_size), cdf[i]);
    
    Interpolator interp_cs{points};
    std::vector<double> upsampled_cs(new_size, 0);
    for (unsigned int i = 0; i < new_size; i++)
        resampled[i] = interp_cs.find_value(double(i) / double(new_size));
}

// input: [0,1], output: [0,1]
static void compute_inverse_CDF(std::vector<double>& cdf, std::vector<double>& inv_cdf)
{
    size_t n = cdf.size();
    int last_c = -1;
    double x0 = 0;
    for (unsigned int i = 0; i < n; ++i) {
        double x1 = cdf[i] * (n - 1);
        double x0_to_x1 = (std::floor(x1) - x0) * (n - 1);
        double cumulated_before_x0 = double(i) / (n - 1.0f);
        for (unsigned int c = last_c + 1; c < std::floor(x1); ++c) {
            inv_cdf[c] = cumulated_before_x0 + (c - x0 + 1.0f) / x0_to_x1;
            last_c = c;
        }
        x0 = std::floor(x1);
        for (unsigned int c = last_c + 1; c < n; c++)
            inv_cdf[c] = 1.0f;
    }
}

std::pair<SPtr<Texture2D>, SPtr<Texture2D>> gaussianize(const Texture2D& image, bool ycbcr) {
    ASSERT(image.is_size_pow2(), "Image to gaussianize must be a size of power of 2.");
    
    static ComputeShader compute_shader("../src/Shaders/gaussianize.comp");
    
    Texture2D histogram(hist_width, hist_height, GL_R32I);
    Texture2D cdf(cdf_width, hist_height, GL_R32F);
    auto gaussianized = std::make_shared<Texture2D>(image.width(), image.height(), GL_RGBA32F);

    compute_shader.use();
    compute_shader["YCbCr"] = ycbcr;

    if(image.internal_format() != GL_RGBA8) {
        ERROR("Invalid image format for gaussianizaition");
    }
    glBindImageTexture(0, image.id(),         0, GL_TRUE, 0, GL_READ_ONLY, GL_RGBA8);
    glBindImageTexture(1, histogram.id(),     0, GL_TRUE, 0, GL_READ_WRITE, GL_R32I);
    glBindImageTexture(2, cdf.id(),           0, GL_TRUE, 0, GL_READ_WRITE, GL_R32F);
    glBindImageTexture(3, gaussianized->id(), 0, GL_TRUE, 0, GL_WRITE_ONLY, GL_RGBA32F);

    // init hist and image with zeros
    compute_shader["uStep"] = 0;
    glDispatchCompute(image.width()/32, image.height()/32, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    // compute histogram
    compute_shader["uStep"] = 1;
    glDispatchCompute(image.width()/32, image.height()/32, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    // recover histogram on CPU
    GLsizei hist_size = hist_width * hist_height;
    std::vector<GLuint> hist_data(hist_size);
    glGetTextureImage(histogram.id(), 0, GL_RED_INTEGER, GL_UNSIGNED_INT, hist_size * sizeof(GLuint), hist_data.data());

    // compute cdf
    std::vector<double> cdf_data(hist_size, 0);
    std::partial_sum(hist_data.begin(),			 hist_data.begin() + 256,	 cdf_data.begin());
    std::partial_sum(hist_data.begin() + 256,	 hist_data.begin() + 2 * 256, cdf_data.begin() + 256);
    std::partial_sum(hist_data.begin() + 2 * 256, hist_data.end(),			 cdf_data.begin() + 2 * 256);

    std::vector<std::vector<double>> cdf_data_per_channel(3, std::vector<double>(hist_width, 0));

    // normalize cdf
    double sum = static_cast<double>(image.width() * image.height());
    for (unsigned int i = 0; i < hist_width; i++) {
        for (unsigned int k = 0; k < 3; k++) {
            cdf_data[i + k * size_t(hist_width)] /= sum;
            cdf_data_per_channel[k][i] = cdf_data[i + k * size_t(hist_width)];
        }
    }

    // compute gaussianized inv cdf
    std::vector<double> cdf_data_resampled(cdf_width * hist_height, 0);
    std::vector<float> inv_cdf_LUT;

    for (int k = 0; k < 3; k++) {
        std::vector<double> resampled_cdf(cdf_width, 0);
        resample_CDF(cdf_data_per_channel[k], resampled_cdf);
        for (size_t i = 0; i < cdf_width; i++)
            cdf_data_resampled[i + k * cdf_width] = invCDF_truncated(static_cast<float>(resampled_cdf[i]), 0.5f, 1.0f / 6.0f);

        std::vector<double> inv_cdf_64(resampled_cdf.size(), 0);
        compute_inverse_CDF(resampled_cdf, inv_cdf_64);
        std::vector<float> inv_cdf(inv_cdf_64.size(), 0.f);
        for(unsigned int i = 0; i < inv_cdf.size(); i++)
            inv_cdf[i] = static_cast<float>(inv_cdf_64[i]);
        
        inv_cdf_LUT.insert(inv_cdf_LUT.end(), inv_cdf.begin(), inv_cdf.end());
    }

    std::vector<GLfloat> cdf_GPU(cdf_data_resampled.size());
    for (unsigned int i = 0; i < cdf_data_resampled.size(); i++)
        cdf_GPU[i] = static_cast<GLfloat>(cdf_data_resampled[i]);

    glTextureSubImage2D(cdf.id(), 0, 0, 0, cdf_width, hist_height, GL_RED, GL_FLOAT, cdf_GPU.data());
    compute_shader["cdf_size"] = cdf_width;

    // gaussianize
    compute_shader["uStep"] = 2;
    glDispatchCompute(image.width()/32, image.height()/32, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    // Create the inverse CDF LUT texture
    auto inv_cdf_tex = std::make_shared<Texture2D>(cdf_width, hist_height, GL_R32F);
    glTextureSubImage2D(inv_cdf_tex->id(), 0, 0, 0, cdf_width, hist_height, GL_RED, GL_FLOAT, inv_cdf_LUT.data());

    return std::make_pair(gaussianized, inv_cdf_tex);
}
