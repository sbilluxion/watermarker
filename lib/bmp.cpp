#include "bmp.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

// Отключаем выравнивание между полями структур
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
    int32_t x_pixels_per_meter;
    int32_t y_pixels_per_meter;
    uint32_t colors_used;
    uint32_t important_colors;
};

#pragma pack(pop)

static_assert(sizeof(BmpFileHeader) == 14);
static_assert(sizeof(BmpInfoHeader) == 40);
static_assert(sizeof(Pixel) == 3);

// Размер каждой строки BMP должен быть кратен 4 байтам
static uint32_t GetPadding(uint64_t row_size) {
    return (4 - row_size % 4) % 4;
}

uint32_t ImageBMP::width() const {
    return width_;
}

uint32_t ImageBMP::height() const {
    return height_;
}

Pixel& ImageBMP::pixel(uint32_t x, uint32_t y) {
    if(x >= width_ || y >= height_) {
        throw std::out_of_range("Invalid pixel coordinates");
    }

    return pixels_[static_cast<size_t>(y) * width_ + x];
}

const Pixel& ImageBMP::pixel(uint32_t x, uint32_t y) const {
    if(x >= width_ || y >= height_) {
        throw std::out_of_range("Invalid pixel coordinates");
    }

    return pixels_[static_cast<size_t>(y) * width_ + x];
}

bool ImageBMP::load(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);

    if(!file.is_open()) {
        return false;
    }

    // Получаем размер файла и возвращаемся в начало
    std::streamoff file_size = file.tellg();
    std::streamoff header_size = sizeof(BmpFileHeader) + sizeof(BmpInfoHeader);

    if(file_size < header_size) {
        return false;
    }

    file.seekg(0);

    BmpFileHeader file_header{};
    BmpInfoHeader info_header{};

    // Считываем заголовки файла и изображения
    file.read(reinterpret_cast<char*>(&file_header), sizeof(file_header));
    file.read(reinterpret_cast<char*>(&info_header), sizeof(info_header));

    if(!file) {
        return false;
    }

    // Проверяем сигнатуру BM
    if(file_header.signature != 0x4D42) {
        return false;
    }

    // Поддерживаем информационные заголовки BMP V3 и V5
    if(info_header.header_size != 40 && info_header.header_size != 124) {
        return false;
    }

    // Поддерживаем только 24-битные BMP без сжатия
    if(info_header.planes != 1 || info_header.bits_per_pixel != bitDepth() ||
        info_header.compression != 0) {
        return false;
    }

    if(info_header.width <= 0 || info_header.height == 0 ||
        info_header.height == INT32_MIN) {
        return false;
    }

    // Пиксели должны начинаться после обоих заголовков
    if(file_header.offset < sizeof(BmpFileHeader) + info_header.header_size) {
        return false;
    }

    bool top_down = false;

    // Отрицательная высота означает хранение строк сверху вниз
    if(info_header.height < 0) {
        top_down = true;
        info_header.height = -info_header.height;
    }

    uint32_t width = info_header.width;
    uint32_t height = info_header.height;

    uint64_t row_size = static_cast<uint64_t>(width) * sizeof(Pixel);
    uint32_t padding = GetPadding(row_size);
    uint64_t image_size = (row_size + padding) * height;

    // Проверяем, что файл содержит все пиксели
    if(file_header.offset + image_size > UINT32_MAX ||
        file_header.offset + image_size > static_cast<uint64_t>(file_size)) {
        return false;
    }

    std::vector<Pixel> pixels(static_cast<size_t>(width) * height);

    // Переходим к началу пикселей
    file.seekg(file_header.offset);

    for(uint32_t i = 0; i < height; ++i) {
        uint32_t y = i;

        // При положительной высоте строки хранятся снизу вверх
        if(!top_down) {
            y = height - i - 1;
        }

        Pixel* row = pixels.data() + static_cast<size_t>(y) * width;

        file.read(reinterpret_cast<char*>(row), row_size);

        // Пропускаем байты выравнивания
        file.ignore(padding);

        if(!file) {
            return false;
        }
    }

    width_ = width;
    height_ = height;
    pixels_ = std::move(pixels);

    return true;
}

bool ImageBMP::save(const std::string& filename) const {
    if(pixels_.empty()) {
        return false;
    }

    uint64_t row_size = static_cast<uint64_t>(width_) * sizeof(Pixel);
    uint32_t padding = GetPadding(row_size);
    uint64_t image_size = (row_size + padding) * height_;

    uint32_t header_size = sizeof(BmpFileHeader) + sizeof(BmpInfoHeader);

    if(header_size + image_size > UINT32_MAX) {
        return false;
    }

    BmpFileHeader file_header{};
    BmpInfoHeader info_header{};

    // Заполняем заголовок файла
    file_header.signature = 0x4D42;
    file_header.file_size = header_size + image_size;
    file_header.offset = header_size;

    // Заполняем заголовок изображения
    info_header.header_size = sizeof(BmpInfoHeader);
    info_header.width = width_;
    info_header.height = height_;
    info_header.planes = 1;
    info_header.bits_per_pixel = bitDepth();
    info_header.compression = 0;
    info_header.image_size = image_size;

    std::ofstream file(filename, std::ios::binary);

    if(!file.is_open()) {
        return false;
    }

    file.write(reinterpret_cast<const char*>(&file_header), sizeof(file_header));
    file.write(reinterpret_cast<const char*>(&info_header), sizeof(info_header));

    if(!file) {
        return false;
    }

    char empty_bytes[3] = {};

    // Записываем строки изображения снизу вверх
    for(uint32_t i = 0; i < height_; ++i) {
        uint32_t y = height_ - i - 1;

        const Pixel* row = pixels_.data() + static_cast<size_t>(y) * width_;

        file.write(reinterpret_cast<const char*>(row), row_size);

        // Дополняем строку нулевыми байтами до кратности 4
        file.write(empty_bytes, padding);

        if(!file) {
            return false;
        }
    }

    file.close();

    return !file.fail();
}
