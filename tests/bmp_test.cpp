#include "bmp_fixture.hpp"

#include <stdexcept>

// Проверяем чтение, изменение и сохранение изображения
// для всех значений padding и обоих порядков хранения строк.
// Проверяем выход за границы и сохранение данных при ошибке загрузки.
TEST_F(BmpFiles, LoadAndSave) {
    for(uint32_t width = 1; width <= 4; ++width) {
        for(bool top_down : {false, true}) {
            SCOPED_TRACE(width);
            SCOPED_TRACE(top_down);

            // Создаем изображение из двух строк разного цвета
            Rows rows(2);
            rows[0] = Row(width, {1, 2, 3});
            rows[1] = Row(width, {4, 5, 6});

            // Добавляем 3 байта между заголовками и пикселями
            writeFile("input.bmp", bitmap(rows, top_down, 3));

            ImageBMP image;

            ASSERT_TRUE(image.load("input.bmp"));

            EXPECT_EQ(image.width(), width);
            EXPECT_EQ(image.height(), 2u);
            EXPECT_EQ(image.bitDepth(), 24);

            // Проверяем правильность расположения строк
            EXPECT_EQ(image.pixel(0, 0).blue, 1);
            EXPECT_EQ(image.pixel(width - 1, 1).red, 6);

            // Проверяем выход за границы изображения
            EXPECT_THROW(image.pixel(width, 0), std::out_of_range);
            EXPECT_THROW(image.pixel(0, 2), std::out_of_range);

            // Изменяем цвет первого пикселя
            image.pixel(0, 0).red = 99;
            rows[0][0].red = 99;

            // При неудачной загрузке старое изображение должно сохраниться
            EXPECT_FALSE(image.load("missing.bmp"));

            ASSERT_TRUE(image.save("output.bmp"));

            // Сравниваем сохраненный файл с эталонным
            EXPECT_EQ(readFile("output.bmp"), bitmap(rows));

            ASSERT_TRUE(image.load("output.bmp"));
            EXPECT_EQ(image.pixel(0, 0).red, 99);
        }
    }
}

// Проверяем, что при попытке сохранить пустое изображение
// метод возвращает false и файл не создается.
TEST_F(BmpFiles, SaveEmptyImage) {
    ImageBMP image;

    EXPECT_FALSE(image.save("empty.bmp"));
    EXPECT_FALSE(fs::exists("empty.bmp"));
}

// Проверяем обработку файлов с неполным заголовком,
// недостаточным количеством пиксельных данных или отсутствующим padding.
TEST_F(BmpFiles, LoadTruncatedFile) {
    Rows rows(1, Row(1, {1, 2, 3}));
    Bytes bytes = bitmap(rows);

    // Полный размер изображения 1x1 составляет 58 байт
    uint32_t sizes[] = {0, 53, 56, 57};

    for(uint32_t size : sizes) {
        SCOPED_TRACE(size);

        Bytes data = bytes;
        data.resize(size);

        writeFile("bad.bmp", data);

        ImageBMP image;

        EXPECT_FALSE(image.load("bad.bmp"));
    }
}

// Поочередно изменяем поля заголовков на некорректные значения
// и проверяем, что такие файлы не загружаются.
TEST_F(BmpFiles, LoadInvalidHeader) {
    Rows rows(1, Row(1, {1, 2, 3}));
    Bytes bytes = bitmap(rows);

    // Смещения проверяемых полей заголовков
    uint32_t offsets[] = {0, 10, 14, 18, 22, 26, 28, 30};

    for(uint32_t offset : offsets) {
        SCOPED_TRACE(offset);

        Bytes data = bytes;

        // Для поля compression устанавливаем неподдерживаемое сжатие
        if(offset == 30) {
            data[offset] = 1;
        } else {
            data[offset] = 0;
        }

        writeFile("bad.bmp", data);

        ImageBMP image;

        EXPECT_FALSE(image.load("bad.bmp"));
    }
}

// Проверяем корректность чтения пикселей BMP V5
// с расширенным информационным заголовком размером 124 байта.
TEST_F(BmpFiles, LoadBmpV5) {
    Rows rows(1, Row(1, {10, 20, 30}));

    // Расширяем информационный заголовок с 40 до 124 байт
    Bytes bytes = bitmap(rows, false, 124 - 40);
    bytes[14] = 124;

    writeFile("v5.bmp", bytes);

    ImageBMP image;

    ASSERT_TRUE(image.load("v5.bmp"));

    EXPECT_EQ(image.pixel(0, 0).blue, 10);
    EXPECT_EQ(image.pixel(0, 0).green, 20);
    EXPECT_EQ(image.pixel(0, 0).red, 30);
}

// Проверяем корректность чтения пикселей BMP V5
// с расширенным информационным заголовком размером 124 байта.
TEST_F(BmpFiles, InvalidBmpV5Offset) {
    Rows rows(1, Row(1, {10, 20, 30}));

    Bytes bytes = bitmap(rows, false, 124 - 40);
    bytes[14] = 124;

    // Минимальное смещение для BMP V5 составляет 138 байт
    bytes[10] = 137;

    writeFile("bad.bmp", bytes);

    ImageBMP image;

    EXPECT_FALSE(image.load("bad.bmp"));
}
