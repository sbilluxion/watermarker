#pragma once

#include "bmp.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>

namespace fs = std::filesystem;
using Bytes = std::vector<std::uint8_t>;
using Row = std::vector<Pixel>;
using Rows = std::vector<Row>;

// Независимый образец BMP. Строки передаются сверху вниз.
inline Bytes bitmap(const Rows& rows, bool topDown = false, unsigned gap = 0) {
    const unsigned width = rows.front().size();
    const unsigned height = rows.size();
    const unsigned stride = (3 * width + 3) / 4 * 4;
    Bytes data(54 + gap, 0);
    auto put32 = [&](unsigned pos, std::uint32_t value) {
        for (unsigned i = 0; i < 4; ++i) {
            data[pos + i] = static_cast<std::uint8_t>(value >> (8 * i));
        }
    };
    data[0] = 'B';
    data[1] = 'M';
    put32(2, 54 + gap + stride * height);
    put32(10, 54 + gap);
    put32(14, 40);
    put32(18, width);
    put32(22, topDown ? -height : height);
    data[26] = 1;
    data[28] = 24;
    put32(34, stride * height);
    for (unsigned i = 0; i < height; ++i) {
        for (Pixel p : rows[topDown ? i : height - 1 - i]) {
            data.insert(data.end(), {p.blue, p.green, p.red});
        }
        data.insert(data.end(), stride - 3 * width, 0);
    }
    return data;
}

class BmpFiles : public testing::Test {
    const fs::path original = fs::current_path();
    const fs::path dir = original / ("bmp-test-" + std::to_string(std::random_device{}()));
    bool created = false;

protected:
    void SetUp() override {
        created = fs::create_directory(dir);
        ASSERT_TRUE(created);
        fs::current_path(dir);
    }

    void TearDown() override {
        fs::current_path(original);
        if (created) fs::remove_all(dir);
    }

    static void writeFile(const char* name, const Bytes& data) {
        std::ofstream out(name, std::ios::binary);
        out.write(reinterpret_cast<const char*>(data.data()), data.size());
        out.close();
        ASSERT_TRUE(out);
    }

    static Bytes readFile(const char* name) {
        std::ifstream in(name, std::ios::binary);
        EXPECT_TRUE(in);
        return Bytes(std::istreambuf_iterator<char>(in), {});
    }
};
