#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct Pixel {
    uint8_t blue;
    uint8_t green;
    uint8_t red;
};

class BmpImage {
public:
    bool Load(const std::string& path);
    bool Save(const std::string& path) const;

    int GetWidth() const;
    int GetHeight() const;

    Pixel& GetPixel(int x, int y);
    const Pixel& GetPixel(int x, int y) const;

private:
    int width = 0;
    int height = 0;
    uint16_t bits_per_pixel = 24;
    std::vector<Pixel> pixels;
};
