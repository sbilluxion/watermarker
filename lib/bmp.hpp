#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct Pixel {
    uint8_t blue = 0;
    uint8_t green = 0;
    uint8_t red = 0;
};

class ImageBMP {
public:
    bool load(const std::string& filename);
    bool save(const std::string& filename) const;

    uint32_t width() const;
    uint32_t height() const;
    static constexpr uint16_t bitDepth() {
        return 24;
    }

    Pixel& pixel(uint32_t x, uint32_t y);
    const Pixel& pixel(uint32_t x, uint32_t y) const;

private:
    uint32_t width_ = 0;
    uint32_t height_ = 0;
    std::vector<Pixel> pixels_;
};
