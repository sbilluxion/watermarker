#include "bmp_fixture.hpp"
#include <tuple>

class BmpRoundTrip : public BmpFiles,
                     public testing::WithParamInterface<std::tuple<unsigned, bool>> {};

TEST_P(BmpRoundTrip, ReadsEditsAndSaves) {
    const auto [width, topDown] = GetParam();
    Rows rows{Row(width, {1, 2, 3}), Row(width, {4, 5, 6})};
    writeFile("input.bmp", bitmap(rows, topDown, 3));
    ImageBMP image;
    ASSERT_TRUE(image.load("input.bmp"));
    EXPECT_EQ(image.width(), width);
    EXPECT_EQ(image.height(), 2u);
    EXPECT_EQ(image.bitDepth(), 24);
    EXPECT_EQ(image.pixel(0, 0).blue, 1);
    EXPECT_EQ(image.pixel(width - 1, 1).red, 6);
    EXPECT_THROW(image.pixel(width, 0), std::out_of_range);
    EXPECT_THROW(image.pixel(0, 2), std::out_of_range);

    image.pixel(0, 0).red = 99;
    rows[0][0].red = 99;
    EXPECT_FALSE(image.load("missing.bmp"));
    ASSERT_TRUE(image.save("output.bmp"));
    EXPECT_EQ(readFile("output.bmp"), bitmap(rows));
    ASSERT_TRUE(image.load("output.bmp"));
    EXPECT_EQ(image.pixel(0, 0).red, 99);
}

INSTANTIATE_TEST_SUITE_P(PaddingAndOrientation, BmpRoundTrip,
    testing::Combine(testing::Values(1u, 2u, 3u, 4u), testing::Bool()));

TEST_F(BmpFiles, CannotSaveEmptyImage) {
    EXPECT_FALSE(ImageBMP{}.save("empty.bmp"));
    EXPECT_FALSE(fs::exists("empty.bmp"));
}

TEST_F(BmpFiles, RejectsTruncatedFiles) {
    auto bytes = bitmap({{{1, 2, 3}}});
    for (unsigned size : {0u, 53u, 56u, 57u}) {
        SCOPED_TRACE(size);
        writeFile("bad.bmp", Bytes(bytes.begin(), bytes.begin() + size));
        EXPECT_FALSE(ImageBMP{}.load("bad.bmp"));
    }
}

TEST_F(BmpFiles, RejectsInvalidHeaders) {
    const auto valid = bitmap({{{1, 2, 3}}});
    for (unsigned offset : {0u, 10u, 14u, 18u, 22u, 26u, 28u, 30u}) {
        SCOPED_TRACE(offset);
        auto bytes = valid;
        bytes[offset] = offset == 30 ? 1 : 0;
        writeFile("bad.bmp", bytes);
        EXPECT_FALSE(ImageBMP{}.load("bad.bmp"));
    }
}

TEST_F(BmpFiles, ReadsV5PixelsAfterExtendedHeader) {
    auto bytes = bitmap({{{10, 20, 30}}}, false, 124 - 40);
    bytes[14] = 124;
    writeFile("v5.bmp", bytes);
    ImageBMP image;
    ASSERT_TRUE(image.load("v5.bmp"));
    EXPECT_EQ(image.pixel(0, 0).blue, 10);
    EXPECT_EQ(image.pixel(0, 0).green, 20);
    EXPECT_EQ(image.pixel(0, 0).red, 30);
}

TEST_F(BmpFiles, RejectsPixelOffsetInsideV5Header) {
    auto bytes = bitmap({{{10, 20, 30}}}, false, 124 - 40);
    bytes[14] = 124;
    bytes[10] = 137;
    writeFile("bad.bmp", bytes);
    EXPECT_FALSE(ImageBMP{}.load("bad.bmp"));
}
