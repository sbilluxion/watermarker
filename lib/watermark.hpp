#pragma once

#include "bmp.hpp"

// Изменяет оригинал на месте. Если метка не помещается, оставляет его без изменений.
bool applyWatermark(ImageBMP& image, const ImageBMP& mark);
