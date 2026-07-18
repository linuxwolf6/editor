#include <cstdio>
#include <filesystem>
#include <vector>

#include <gtest/gtest.h>
#include <png.h>

#include "lw_pngwrite.h"

namespace
{
struct PngImage
{
    int width = 0;
    int height = 0;
    int bitDepth = 0;
    int colorType = 0;
    std::vector<uint8_t> pixels;
};

static PngImage ReadPng(const std::filesystem::path &path)
{
    PngImage image;
    FILE *fp = fopen(path.string().c_str(), "rb");
    if (!fp)
    {
        return image;
    }

    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png)
    {
        fclose(fp);
        return image;
    }

    png_infop info = png_create_info_struct(png);
    if (!info)
    {
        png_destroy_read_struct(&png, nullptr, nullptr);
        fclose(fp);
        return image;
    }

    if (setjmp(png_jmpbuf(png)))
    {
        png_destroy_read_struct(&png, &info, nullptr);
        fclose(fp);
        return image;
    }

    png_init_io(png, fp);
    png_read_info(png, info);

    image.width = (int)png_get_image_width(png, info);
    image.height = (int)png_get_image_height(png, info);
    image.bitDepth = (int)png_get_bit_depth(png, info);
    image.colorType = (int)png_get_color_type(png, info);

    std::vector<png_bytep> rows(image.height);
    image.pixels.resize(image.width * image.height * 3);
    for (int y = 0; y < image.height; ++y)
    {
        rows[y] = (png_bytep)(image.pixels.data() + (y * image.width * 3));
    }

    png_read_update_info(png, info);
    png_read_image(png, rows.data());
    png_read_end(png, nullptr);

    png_destroy_read_struct(&png, &info, nullptr);
    fclose(fp);
    return image;
}
}

TEST(PngExport, WritesTrueColorRgb)
{
    const auto path = std::filesystem::temp_directory_path() / "legacyeditor_png_export_test.png";
    const uint8_t pixels[] = {
        255, 0, 0,
        0, 255, 0,
        0, 0, 255,
        255, 255, 255,
    };

    ASSERT_TRUE(lwlib::WriteTrueColorPng(path, pixels, 2, 2, 2 * 3));

    const PngImage image = ReadPng(path);
    EXPECT_EQ(image.width, 2);
    EXPECT_EQ(image.height, 2);
    EXPECT_EQ(image.bitDepth, 8);
    EXPECT_EQ(image.colorType, PNG_COLOR_TYPE_RGB);
    EXPECT_EQ(image.pixels, std::vector<uint8_t>(pixels, pixels + sizeof(pixels)));

    std::filesystem::remove(path);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
