#pragma once

// from Procedural Stochastic Textures by Tiling and Blending, Deliot et al., sample code

/// Computes the CDF of a Gaussian distribution with the given
/// mean and standard deviation
float CDF(float x, float mu, float sigma);

/// Computes the inverse CDF of a gaussian distribution with the given
/// mean and standard deviation.
float invCDF(float U, float mu, float sigma);

/// Computes the CDF of the truncated Gaussian distribution with the
/// given mean and standard deviation.
float CDF_truncated(float x, float mu, float sigma);

/// Computes the inverse CDF of the truncated Gaussian distribution with
/// the given mean and standard deviation.
float invCDF_truncated(float U, float mu, float sigma);