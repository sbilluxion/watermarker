#include "watermark.hpp"

bool applyWatermark(ImageBMP& image, const ImageBMP& mark) {
    if (!mark.width() || !mark.height() ||
        mark.width() > image.width() || mark.height() > image.height()) {
        return false;
    }

    // Совмещаем правые нижние углы. Координаты отсчитываются сверху слева.
    const auto left = image.width() - mark.width();
    const auto top = image.height() - mark.height();
    for (std::uint32_t y = 0; y < mark.height(); ++y) {
        for (std::uint32_t x = 0; x < mark.width(); ++x) {
            Pixel& dst = image.pixel(left + x, top + y);
            const Pixel& src = mark.pixel(x, y);
            // Прозрачность 50%. Сложение выполняется в int до деления.
            dst.blue = (dst.blue + src.blue) / 2;
            dst.green = (dst.green + src.green) / 2;
            dst.red = (dst.red + src.red) / 2;
        }
    }
    return true;
}
