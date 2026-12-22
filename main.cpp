#include "lib/watermark.hpp"

#include <filesystem>
#include <iostream>
#include <sstream>

int main(int argc, char** argv) {
    if (argc != 4 && argc != 5) {
        std::cerr << "Использование: " << argv[0] << " original.bmp mark.bmp output.bmp [alpha]\n";
        return 1;
    }

    double alpha = defaultAlpha;
    if (argc == 5) {
        std::istringstream input(argv[4]);
        if (!(input >> std::noskipws >> alpha) || !input.eof()) {
            std::cerr << "Введите alpha числом без знака процента.\\n";
            return 1;
        }
        if (alpha >= 30 && alpha <= 50) {
            alpha /= 100;
        }
        if (!isValidAlpha(alpha)) {
            std::cerr << "Допустимые значения alpha: 0.3–0.5 или 30–50 включительно.\n";
            return 1;
        }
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
    if (!applyWatermark(image, mark, alpha)) {
        std::cerr << "Водяной знак больше оригинала.\n";
        return 1;
    }
    if (!image.save(argv[3])) {
        std::cerr << "Не удалось сохранить результат: " << argv[3] << '\n';
        return 1;
    }
    std::cout << "Изображение сохранено: " << argv[3] << '\n';
}
