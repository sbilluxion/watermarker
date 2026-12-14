#include "bmp.hpp"

#include <fstream>

#pragma pack(push, 1)

struct BmpFileHeader {
    uint16_t signature;
    uint32_t file_size;
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t offset;
};

struct BmpInfoHeader {
    uint32_t header_size;
    int32_t width;
    int32_t height;
    uint16_t planes;
    uint16_t bits_per_pixel;
    uint32_t compression;
    uint32_t image_size;
    int32_t x_resolution;
    int32_t y_resolution;
    uint32_t colors_used;
    uint32_t important_colors;
};

#pragma pack(pop)

bool BmpImage::Load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return false;
    }

    BmpFileHeader file_header;
    BmpInfoHeader info_header;

    if (!in.read(reinterpret_cast<char*>(&file_header), sizeof(file_header))) {
        return false;
    }

    if (!in.read(reinterpret_cast<char*>(&info_header), sizeof(info_header))) {
        return false;
    }

    if (file_header.signature != 0x4D42 || file_header.offset < 54) {
        return false;
    }

    if (info_header.header_size != 40 || info_header.planes != 1) {
        return false;
    }

    if (info_header.bits_per_pixel != 24 || info_header.compression != 0) {
        return false;
    }

    if (info_header.width <= 0 || info_header.height == 0 ||
        info_header.height == INT32_MIN) {
        return false;
    }

    int w = info_header.width;
    int h = info_header.height;
    bool bottom_up = h > 0;
    if (h < 0) {
        h = -h;
    }

    uint64_t row_size = static_cast<uint64_t>(w) * 3;
    int padding = (4 - row_size % 4) % 4;

    in.seekg(0, std::ios::end);
    int64_t file_size = in.tellg();

    if (file_size < 0 || file_size < file_header.offset + (row_size + padding) * h) {
        return false;
    }

    in.seekg(file_header.offset, std::ios::beg);

    std::vector<Pixel> data(static_cast<uint64_t>(w) * h);
    for (int i = 0; i < h; ++i) {
        int row = i;
        if (bottom_up) {
            row = h - i - 1;
        }

        uint64_t pos = static_cast<uint64_t>(row) * w;

        if (!in.read(reinterpret_cast<char*>(&data[pos]), row_size)) {
            return false;
        }

        in.ignore(padding);
    }

    width = w;
    height = h;
    bits_per_pixel = info_header.bits_per_pixel;
    pixels.swap(data);

    return true;
}

bool BmpImage::Save(const std::string& path) const {
    if (width <= 0 || height <= 0) {
        return false;
    }

    uint64_t row_size = static_cast<uint64_t>(width) * 3;
    int padding = (4 - row_size % 4) % 4;
    uint64_t image_size = (row_size + padding) * height;

    if (image_size > UINT32_MAX - 54) {
        return false;
    }

    std::ofstream out(path, std::ios::binary);
    if (!out) {
        return false;
    }

    BmpFileHeader file_header{};
    BmpInfoHeader info_header{};

    file_header.signature = 0x4D42;
    file_header.file_size = 54 + image_size;
    file_header.offset = 54;

    info_header.header_size = 40;
    info_header.width = width;
    info_header.height = height;
    info_header.planes = 1;
    info_header.bits_per_pixel = bits_per_pixel;
    info_header.image_size = image_size;

    if (!out.write(reinterpret_cast<const char*>(&file_header), sizeof(file_header))) {
        return false;
    }
    if (!out.write(reinterpret_cast<const char*>(&info_header), sizeof(info_header))) {
        return false;
    }

    char empty[3] = {};

    for (int i = height - 1; i >= 0; --i) {
        uint64_t pos = static_cast<uint64_t>(i) * width;

        if (!out.write(reinterpret_cast<const char*>(&pixels[pos]), row_size)) {
            return false;
        }

        if (!out.write(empty, padding)) {
            return false;
        }
    }

    out.close();
    return !out.fail();
}
