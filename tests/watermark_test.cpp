#include "bmp_fixture.hpp"
#include <cstdlib>

namespace {
constexpr Pixel color{10, 101, 240}, black{0, 0, 0}, white{255, 255, 255};
constexpr Pixel dark{5, 50, 120}, light{132, 178, 247};

class Watermark : public BmpFiles {
protected:
    void SetUp() override {
        ASSERT_NO_FATAL_FAILURE(BmpFiles::SetUp());
        writeFile("base.bmp", bitmap(Rows(3, Row(3, color))));
        writeFile("mark.bmp", bitmap({{white}}));
    }

    static int run(const std::string& args = "base.bmp mark.bmp out.bmp") {
        std::string command = "\"" WATERMARK_EXE "\" " + args;
#ifdef _WIN32
        command = "\"" + command + "\"";
#endif
        return std::system(command.c_str());
    }

    static void checkBlend(Pixel mark, Pixel expected) {
        writeFile("mark.bmp", bitmap(Rows(3, Row(3, mark))));
        ASSERT_EQ(run(), 0);
        EXPECT_EQ(readFile("out.bmp"), bitmap(Rows(3, Row(3, expected))));
    }
};

TEST_F(Watermark, IdenticalImages) { checkBlend(color, color); }
TEST_F(Watermark, WhiteLightens) { checkBlend(white, light); }
TEST_F(Watermark, BlackDarkens) { checkBlend(black, dark); }

TEST_F(Watermark, PlacesSmallerMarkAtBottomRight) {
    writeFile("mark.bmp", bitmap({{white, black}, {black, white}}, true));
    ASSERT_EQ(run(), 0);
    EXPECT_EQ(readFile("out.bmp"), bitmap({{color, color, color},
                                           {color, light, dark},
                                           {color, dark, light}}));
}

TEST_F(Watermark, ProtectsInputs) {
    for (const std::string name : {"base.bmp", "mark.bmp"}) {
        const auto before = readFile(name.c_str());
        EXPECT_NE(run("base.bmp mark.bmp " + name), 0);
        EXPECT_EQ(readFile(name.c_str()), before);
    }
}

TEST_F(Watermark, RejectsOversizedMark) {
    for (const auto& rows : {Rows{Row(4, white)}, Rows(4, Row(1, black))}) {
        writeFile("mark.bmp", bitmap(rows));
        EXPECT_NE(run(), 0);
        EXPECT_FALSE(fs::exists("out.bmp"));
    }
}

TEST_F(Watermark, RejectsInvalidInput) {
    writeFile("mark.bmp", {1, 2, 3});
    EXPECT_NE(run(), 0);
    EXPECT_NE(run("missing.bmp base.bmp out.bmp"), 0);
    EXPECT_FALSE(fs::exists("out.bmp"));
}

TEST_F(Watermark, RequiresArguments) {
    EXPECT_NE(run(""), 0);
}
} // namespace
