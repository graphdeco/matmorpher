#pragma once

// from Procedural Stochastic Textures by Tiling and Blending, Deliot et al., sample code
float CDF(float x, float mu, float sigma);
float invCDF(float U, float mu, float sigma);
float CDF_truncated(float x, float mu, float sigma);
float invCDF_truncated(float U, float mu, float sigma);