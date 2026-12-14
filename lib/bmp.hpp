#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct Pixel {
    std::uint8_t blue, green, red;
};

class ImageBMP {
public:
    // При ошибке загрузки прежнее изображение сохраняется.
    bool load(const std::string& filename);
    bool save(const std::string& filename) const;

    std::uint32_t width() const { return width_; }
    std::uint32_t height() const { return height_; }
    static constexpr std::uint16_t bitDepth() { return 24; }

    // Начало координат в левом верхнем углу. При выходе за границы — std::out_of_range.
    Pixel& pixel(std::uint32_t x, std::uint32_t y);
    const Pixel& pixel(std::uint32_t x, std::uint32_t y) const;

private:
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
    std::vector<Pixel> pixels_;
};
