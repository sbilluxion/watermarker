#include "lib/watermark.hpp"

#include <filesystem>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Использование: " << argv[0] << " original.bmp mark.bmp output.bmp\n";
        return 1;
    }

    ImageBMP image, mark;
    if (!image.load(argv[1])) {
        std::cerr << "Не удалось прочитать оригинал: " << argv[1] << '\n';
        return 1;
    }
    if (!mark.load(argv[2])) {
        std::cerr << "Не удалось прочитать водяной знак: " << argv[2] << '\n';
        return 1;
    }

    std::error_code error;
    if (std::filesystem::equivalent(argv[1], argv[3], error) ||
        std::filesystem::equivalent(argv[2], argv[3], error)) {
        std::cerr << "Для результата укажите файл, отличный от входных.\n";
        return 1;
    }
    if (!applyWatermark(image, mark)) {
        std::cerr << "Водяной знак больше оригинала.\n";
        return 1;
    }
    if (!image.save(argv[3])) {
        std::cerr << "Не удалось сохранить результат: " << argv[3] << '\n';
        return 1;
    }
    std::cout << "Изображение сохранено: " << argv[3] << '\n';
}
