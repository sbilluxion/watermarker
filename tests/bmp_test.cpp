#include "../bmp.h"
#include <cassert>
#include <cstdlib>

int main(int argc, char** argv) {
    ImageBMP image;
    assert(!image.save("empty.bmp"));
    if (argc == 1) {
        assert(!image.load("input.bmp"));
        return 0;
    }
    assert(image.load("input.bmp"));
    assert(image.width() == std::stoul(argv[1]));
    assert(image.height() == 2 && image.bitDepth() == 24);
    assert(image.pixel(0, 0).blue == 1);
    assert(image.pixel(image.width() - 1, 1).red == 6);
    image.pixel(0, 0).red = 99;
    assert(!image.load("missing.bmp"));
    assert(image.save("output.bmp"));
    assert(image.load("output.bmp"));
    assert(image.pixel(0, 0).red == 99);
}
