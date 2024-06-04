#include <numeric>

#include "Gaussianize.hpp"
#include "MathUtils.hpp"
#include "ComputeShader.hpp"


static void resampleCDF(const std::vector<double>& cdf, std::vector<double>& resampled)
{
    size_t orig_size = cdf.size();
    size_t new_size = resampled.size();
    std::vector<std::pair<double, double>> points(orig_size);
    for (unsigned int i = 0; i < orig_size; i++)
        points[i] = std::pair<double, double>(double(i) / double(orig_size), cdf[i]);
    
    Interpolator interp_cs{points};
    std::vector<double> upsampled_cs(new_size, 0);
    for (unsigned int i = 0; i < new_size; i++)
        resampled[i] = interp_cs.findValue(double(i) / double(new_size));
}

// input : [0,1], output : [0,1]
static void computeInverseCDF(std::vector<double>& cdf, std::vector<double>& inv_cdf)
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

static const GLsizei histWidth = 256;
static const GLsizei histHeight = 3;
static const GLsizei cdfWidth = 4096;

std::pair<TexPtr, TexPtr> gaussianize(const Texture& image, bool ycbcr) {
    static ComputeShader compute_shader("../src/Shaders/gaussianize.comp");
    
    Texture histogram(histWidth, histHeight, GL_R32I);
    Texture cdf(cdfWidth, histHeight, GL_R32F);
    auto gaussianized = std::make_shared<Texture>(image.width(), image.height(), GL_RGBA32F);

    glUseProgram(compute_shader.id());

    compute_shader["YCbCr"] = ycbcr;

    if(image.internalformat() != GL_RGBA8) {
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
    GLsizei histSize = histWidth * histHeight;
    std::vector<GLuint> histData(histSize);
    glGetTextureImage(histogram.id(), 0, GL_RED_INTEGER, GL_UNSIGNED_INT, histSize * sizeof(GLuint), histData.data());

    // compute cdf
    std::vector<double> cdfData(histSize, 0);
    std::partial_sum(histData.begin(),			 histData.begin() + 256,	 cdfData.begin());
    std::partial_sum(histData.begin() + 256,	 histData.begin() + 2 * 256, cdfData.begin() + 256);
    std::partial_sum(histData.begin() + 2 * 256, histData.end(),			 cdfData.begin() + 2 * 256);

    std::vector<std::vector<double>> cdfDataPerChannel(3, std::vector<double>(histWidth, 0));

    // normalize cdf
    double sum = static_cast<double>(image.width() * image.height());
    for (unsigned int i = 0; i < histWidth; i++) {
        for (unsigned int k = 0; k < 3; k++) {
            cdfData[i + k * size_t(histWidth)] /= sum;
            cdfDataPerChannel[k][i] = cdfData[i + k * size_t(histWidth)];
        }
    }

    // compute gaussianized inv cdf
    std::vector<double> cdfDataResampled(cdfWidth * histHeight, 0);
    std::vector<float> inv_cdf_LUT;

    for (int k = 0; k < 3; k++) {
        std::vector<double> resampled_cdf(cdfWidth, 0);
        resampleCDF(cdfDataPerChannel[k], resampled_cdf);
        for (size_t i = 0; i < cdfWidth; i++)
            cdfDataResampled[i + k * cdfWidth] = invCDFTruncated(static_cast<float>(resampled_cdf[i]), 0.5f, 1.0f / 6.0f);

        std::vector<double> inv_cdf_64(resampled_cdf.size(), 0);
        computeInverseCDF(resampled_cdf, inv_cdf_64);
        std::vector<float> inv_cdf(inv_cdf_64.size(), 0.f);
        for(unsigned int i = 0; i < inv_cdf.size(); i++)
            inv_cdf[i] = static_cast<float>(inv_cdf_64[i]);
        
        inv_cdf_LUT.insert(inv_cdf_LUT.end(), inv_cdf.begin(), inv_cdf.end());
    }

    std::vector<GLfloat> cdfGPU(cdfDataResampled.size());
    for (unsigned int i = 0; i < cdfDataResampled.size(); i++)
        cdfGPU[i] = static_cast<GLfloat>(cdfDataResampled[i]);

    glTextureSubImage2D(cdf.id(), 0, 0, 0, cdfWidth, histHeight, GL_RED, GL_FLOAT, cdfGPU.data());
    compute_shader["cdf_size"] = cdfWidth;

    // gaussianize
    compute_shader["uStep"] = 2;
    glDispatchCompute(image.width()/32, image.height()/32, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    // Create the inverse CDF LUT texture
    auto inv_cdf_tex = std::make_shared<Texture>(cdfWidth, histHeight, GL_R32F);
    glTextureSubImage2D(inv_cdf_tex->id(), 0, 0, 0, cdfWidth, histHeight, GL_RED, GL_FLOAT, inv_cdf_LUT.data());

    glUseProgram(0);

    return std::make_pair(gaussianized, inv_cdf_tex);
}
