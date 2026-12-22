#include "watermark.hpp"

bool applyWatermark(ImageBMP& image, const ImageBMP& mark, double alpha) {
    if (!isValidAlpha(alpha) || !mark.width() || !mark.height() ||
        mark.width() > image.width() || mark.height() > image.height()) {
        return false;
    }

    const auto blend = [alpha](int original, int watermark) {
        return static_cast<std::uint8_t>(original + (watermark - original) * alpha);
    };

    const auto left = image.width() - mark.width();
    const auto top = image.height() - mark.height();
    for (std::uint32_t y = 0; y < mark.height(); ++y) {
        for (std::uint32_t x = 0; x < mark.width(); ++x) {
            Pixel& dst = image.pixel(left + x, top + y);
            const Pixel& src = mark.pixel(x, y);
            dst.blue = blend(dst.blue, src.blue);
            dst.green = blend(dst.green, src.green);
            dst.red = blend(dst.red, src.red);
        }
    }
    return true;
}
