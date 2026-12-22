#pragma once

#include "bmp.hpp"

inline constexpr double defaultAlpha = 0.5;

constexpr bool isValidAlpha(double alpha) {
    return alpha >= 0.3 && alpha <= 0.5;
}

bool applyWatermark(ImageBMP& image, const ImageBMP& mark, double alpha = defaultAlpha);
