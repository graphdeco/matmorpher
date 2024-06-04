#include <vector>
#include <iostream>
#include <chrono>
#include <iterator>
#include <string>
#include <algorithm>

#include "HeightFactor.hpp"

// Parameters of the search
static const GLsizei compute_table_width = 512;
static const GLsizei compute_table_height = 512;
static const GLsizei depth = 128;
static const float height_factor_max_radius = 0.2f;


static void normalize_table(
    std::vector<float>& inputVec, 
    float& hf, 
    float depth,
    float max_radius,
    bool print_histo=false)
{
    // take care of NaNs
    int tab_max_index = std::distance(inputVec.begin(), std::max_element(inputVec.begin(), inputVec.end()));
    float max = inputVec[tab_max_index];
    for (int i = 0; i < inputVec.size(); i++)
    {
        if (inputVec[i] <= 0.00001f) // i.e. sum = 0
            inputVec[i] = max;
    }

    int tab_min_index = std::distance(inputVec.begin(), std::min_element(inputVec.begin(), inputVec.end()));
    hf = max_radius * tab_min_index / depth;
    
    // optionnal : normalize and show inputVec
    float min = inputVec[tab_min_index];
    
    for (int i = 0; i < inputVec.size(); i++)
    {
        inputVec[i] -= min;
        inputVec[i] /= max;
    }

    if (print_histo)
    {
        int histo_height = 20;
        for (int k = histo_height; k > 0; k--)
        {
            for (int i = 0; i < inputVec.size(); i++)
            {
                float hist_val = inputVec[i];
                float bin_val = float(k) / histo_height;
                if (hist_val > bin_val)
                    std::cout << "|";
                else
                    std::cout << " ";
            }
            std::cout << std::endl;
        }
    }
}

void process_diff_table(
    const std::vector<float>& diffTable,
    std::vector<float>& res,
    unsigned int width,
    unsigned int height,
    unsigned int depth)
{
    for (unsigned int d = 0; d < depth; d++)
    {
        float sum = 0;
        for (unsigned int j = 0; j < height; j++)
        {
            for (unsigned int i = 0; i < width; i++)
            {
                size_t index_vec = i + width * (j + height * d);
                float val1 = 0;
                if (std::isnan(diffTable[index_vec]))
                {
                    sum = 0;
                    i = width;
                    j = height;
                }
                else
                {
                    val1 = diffTable[index_vec];
                }
                //float error = abs(val1);
                sum += val1;
            }
        }
        res[d] = sum;
    }
}


float compute_height_factor(const Material& mat) {
    static ComputeShader compute_shader("../src/Shaders/heightfactor.comp");

    // Init gradient texture
    GLuint gradTex;
    glCreateTextures(GL_TEXTURE_2D, 1, &gradTex);
    glTextureStorage2D(gradTex, 1, GL_RGBA32F, compute_table_width, compute_table_height);
    
    // Init table of textures
    GLuint normalTex;
    glCreateTextures(GL_TEXTURE_3D, 1, &normalTex);
    glTextureStorage3D(normalTex, 1, GL_RGBA32F, compute_table_width, compute_table_height, depth);

    // Init difference table
    GLuint diffTex;
    glCreateTextures(GL_TEXTURE_3D, 1, &diffTex);
    glTextureStorage3D(diffTex, 1, GL_R32F, compute_table_width, compute_table_height, depth);

    compute_shader["depth"] = (float)depth;
    compute_shader["max_radius"] = height_factor_max_radius;

    glBindImageTexture(0, gradTex, 0, GL_TRUE, 0, GL_READ_WRITE, GL_RGBA32F);
    glBindImageTexture(1, normalTex, 0, GL_TRUE, 0, GL_READ_WRITE, GL_RGBA32F);
    glBindImageTexture(2, diffTex, 0, GL_TRUE, 0, GL_WRITE_ONLY, GL_R32F);
    glBindTextureUnit( 3, mat.hmr().id());
    glBindTextureUnit( 4, mat.normal().id());

    // Step 0 : compute gradients
    compute_shader["step_"] = 0;
    compute_shader.dispatch(compute_table_width, compute_table_height, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    // Step 1 : compute normal table
    compute_shader["step_"] = 1;
    compute_shader.dispatch(compute_table_width, compute_table_height, depth);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    // Step 2 : compute diff table
    compute_shader["step_"] = 2;
    compute_shader.dispatch(compute_table_width, compute_table_height, depth);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    // Fetch diff table from GPU
    std::vector<GLfloat> diff_table(compute_table_width * compute_table_height * depth);
    glBindTexture(GL_TEXTURE_3D, diffTex);
    glGetTexImage(GL_TEXTURE_3D, 0, GL_RED, GL_FLOAT, diff_table.data());
    std::vector<float> vec_norms(depth, 0);
    float computed_heightF = 0.f;
    process_diff_table(diff_table, vec_norms, compute_table_width, compute_table_height, depth);
    normalize_table(vec_norms, computed_heightF, depth, height_factor_max_radius);

    // Delete normal table & gradient textures on the GPU
    glDeleteTextures(1, &gradTex);
    glDeleteTextures(1, &normalTex);
    glDeleteTextures(1, &diffTex);

    return computed_heightF;
}