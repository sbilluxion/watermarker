#include "bmp.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

namespace {
static_assert(sizeof(Pixel) == 3);
constexpr unsigned headerSize = 14 + 40;

// Поля BMP записаны младшим байтом вперёд.
std::uint32_t readLE(const unsigned char* p, int bytes = 4) {
    std::uint32_t value = 0;
    for (int i = bytes - 1; i >= 0; --i) {
        value = (value << 8) | p[i];
    }
    return value;
}

void writeLE(unsigned char* p, std::uint32_t value, int bytes = 4) {
    for (int i = 0; i < bytes; ++i) {
        p[i] = static_cast<unsigned char>(value);
        value >>= 8;
    }
}

unsigned padding(std::uint64_t rowBytes) {
    return (4 - rowBytes % 4) % 4;
}
}

const Pixel& ImageBMP::pixel(std::uint32_t x, std::uint32_t y) const {
    if (x >= width_ || y >= height_) {
        throw std::out_of_range("BMP pixel coordinates");
    }
    return pixels_.at(y * width_ + x);
}

Pixel& ImageBMP::pixel(std::uint32_t x, std::uint32_t y) {
    return const_cast<Pixel&>(std::as_const(*this).pixel(x, y));
}

bool ImageBMP::load(const std::string& filename) {
    std::ifstream input(filename, std::ios::binary | std::ios::ate);
    const std::streamoff size = input.tellg();
    if (size < headerSize) {
        return false;
    }
    input.seekg(0);
    unsigned char h[headerSize];
    if (!input.read(reinterpret_cast<char*>(h), sizeof h)) {
        return false;
    }

    // Windows BMP v3, одна плоскость, 24 бита на пиксель, без сжатия.
    if (h[0] != 'B' || h[1] != 'M' || readLE(h + 14) != 40 ||
        readLE(h + 26, 2) != 1 || readLE(h + 28, 2) != bitDepth() ||
        readLE(h + 30) != 0) {
        return false;
    }

    const auto offset = readLE(h + 10);
    const auto w = readLE(h + 18);
    const auto rawHeight = readLE(h + 22);
    // Отрицательная высота означает хранение строк сверху вниз.
    const bool topDown = rawHeight > INT32_MAX;
    const auto rows = topDown ? 0u - rawHeight : rawHeight;
    if (!w || w > INT32_MAX || !rows || rows > INT32_MAX || offset < headerSize) {
        return false;
    }

    // Проверяем размер до выделения памяти. В BMP размер файла занимает 32 бита.
    const std::uint64_t rowBytes = 3ULL * w;
    const auto pad = padding(rowBytes);
    const auto end = offset + (rowBytes + pad) * rows;
    if (end > UINT32_MAX || end > static_cast<std::uint64_t>(size)) {
        return false;
    }

    std::vector<Pixel> data(static_cast<std::size_t>(w) * rows);
    input.seekg(offset);
    for (unsigned i = 0; i < rows; ++i) {
        const auto y = topDown ? i : rows - 1 - i;
        char skipped[3];
        if (!input.read(reinterpret_cast<char*>(data.data() + y * w), rowBytes) ||
            !input.read(skipped, pad)) {
            return false;
        }
    }
    pixels_ = std::move(data);
    width_ = w;
    height_ = rows;
    return true;
}

bool ImageBMP::save(const std::string& filename) const {
    if (pixels_.empty()) {
        return false;
    }
    const auto rowBytes = width_ * sizeof(Pixel);
    const auto pad = padding(rowBytes);
    const auto imageSize = (rowBytes + pad) * height_;

    // Создаём стандартные заголовки BITMAPFILEHEADER и BITMAPINFOHEADER.
    unsigned char h[headerSize] = {'B', 'M'};
    writeLE(h + 2, headerSize + imageSize);
    writeLE(h + 10, headerSize);
    writeLE(h + 14, 40);
    writeLE(h + 18, width_);
    writeLE(h + 22, height_);
    writeLE(h + 26, 1, 2);
    writeLE(h + 28, bitDepth(), 2);
    writeLE(h + 34, imageSize);

    std::ofstream output(filename, std::ios::binary);
    if (!output.write(reinterpret_cast<const char*>(h), sizeof h)) {
        return false;
    }
    // Положительная высота в заголовке требует записи снизу вверх.
    for (auto y = height_; y > 0; --y) {
        const Pixel* row = pixels_.data() + (y - 1) * width_;
        output.write(reinterpret_cast<const char*>(row), rowBytes);
        output.write("\0\0\0", pad);
        if (!output) {
            return false;
        }
    }
    output.close();
    return !output.fail();
}
