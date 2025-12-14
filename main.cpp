#include <algorithm>
#include <iostream>
#include <png.h>
#include <cstdio>
#include <vector>
#include <stdexcept>


///AI generated code which loads grayscale png
void load_png_grayscale(const char* filename,
                        std::vector<unsigned char>& out,
                        unsigned& width,
                        unsigned& height)
{
    FILE* fp = fopen(filename, "rb");
    if (!fp) throw std::runtime_error("Cannot open PNG file");

    unsigned char header[8];
    fread(header, 1, 8, fp);
    if (png_sig_cmp(header, 0, 8))
        throw std::runtime_error("Not a PNG file");

    png_structp png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png_ptr) throw std::runtime_error("png_create_read_struct failed");

    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr) {
        png_destroy_read_struct(&png_ptr, nullptr, nullptr);
        throw std::runtime_error("png_create_info_struct failed");
    }

    if (setjmp(png_jmpbuf(png_ptr))) {
        png_destroy_read_struct(&png_ptr, &info_ptr, nullptr);
        fclose(fp);
        throw std::runtime_error("libpng error");
    }

    png_init_io(png_ptr, fp);
    png_set_sig_bytes(png_ptr, 8);

    png_read_info(png_ptr, info_ptr);

    width  = png_get_image_width(png_ptr, info_ptr);
    height = png_get_image_height(png_ptr, info_ptr);
    png_byte color_type = png_get_color_type(png_ptr, info_ptr);
    png_byte bit_depth  = png_get_bit_depth(png_ptr, info_ptr);

    // --- Convert image to 8-bit grayscale ---

    if (bit_depth == 16)
        png_set_strip_16(png_ptr);

    if (color_type == PNG_COLOR_TYPE_PALETTE)
        png_set_palette_to_rgb(png_ptr);           // palette → RGB

    if (color_type == PNG_COLOR_TYPE_RGB ||
        color_type == PNG_COLOR_TYPE_RGB_ALPHA)
        png_set_rgb_to_gray_fixed(png_ptr, 1, -1, -1); // RGB → Gray (libpng default formula)

    if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8)
        png_set_expand_gray_1_2_4_to_8(png_ptr);   // 1/2/4-bit → 8-bit

    if (png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS))
        png_set_tRNS_to_alpha(png_ptr);            // transparency → alpha

    // Remove alpha channel if present
    if (color_type & PNG_COLOR_MASK_ALPHA)
        png_set_strip_alpha(png_ptr);

    png_read_update_info(png_ptr, info_ptr);

    // --- Allocate output buffer (one byte per pixel) ---
    out.resize(width * height);

    std::vector<png_bytep> row_pointers(height);
    for (unsigned y = 0; y < height; y++)
        row_pointers[y] = out.data() + y * width;

    png_read_image(png_ptr, row_pointers.data());

    png_destroy_read_struct(&png_ptr, &info_ptr, nullptr);
    fclose(fp);
}


static inline float lerp(float a, float b, float t)
{
    return a + t * (b - a);
}

///AI generated bilinear image scaling
void scaleImageBilinear(
    const std::vector<unsigned char>& src,
    int srcWidth,
    int srcHeight,
    int channels,
    std::vector<unsigned char>& dst,
    int dstWidth,
    int dstHeight)
{
    dst.resize(dstWidth * dstHeight * channels);

    const float xScale = static_cast<float>(srcWidth)  / dstWidth;
    const float yScale = static_cast<float>(srcHeight) / dstHeight;

    for (int y = 0; y < dstHeight; ++y)
    {
        float srcY = (y + 0.5f) * yScale - 0.5f;
        int y0 = std::clamp(static_cast<int>(srcY), 0, srcHeight - 1);
        int y1 = std::min(y0 + 1, srcHeight - 1);
        float ty = srcY - y0;

        for (int x = 0; x < dstWidth; ++x)
        {
            float srcX = (x + 0.5f) * xScale - 0.5f;
            int x0 = std::clamp(static_cast<int>(srcX), 0, srcWidth - 1);
            int x1 = std::min(x0 + 1, srcWidth - 1);
            float tx = srcX - x0;

            for (int c = 0; c < channels; ++c)
            {
                float c00 = src[(y0 * srcWidth + x0) * channels + c];
                float c10 = src[(y0 * srcWidth + x1) * channels + c];
                float c01 = src[(y1 * srcWidth + x0) * channels + c];
                float c11 = src[(y1 * srcWidth + x1) * channels + c];

                // bilinear interpolation
                float top    = lerp(c00, c10, tx);
                float bottom = lerp(c01, c11, tx);
                float value  = lerp(top, bottom, ty);

                dst[(y * dstWidth + x) * channels + c] =
                    static_cast<unsigned char>(std::clamp(value, 0.0f, 255.0f));
            }
        }
    }
}

int main() {
    std::cout << "Hello, World!, let us scale the input images to a less reasonable size" << std::endl;

    std::vector<unsigned char> inputData;
    unsigned inputWidth, inputHeight;

    load_png_grayscale("riverDistance.png", inputData, inputWidth, inputHeight);

    std::cout<<"Loaded png"<<std::endl;

    int outputWidth = 16384;
    int outputHeight = 16384;

    std::cout<<"Scaling to "<<outputWidth<<" by "<<outputHeight<<std::endl;

    std::vector<unsigned char> data(outputWidth* outputHeight);

    scaleImageBilinear(
        inputData,
        inputWidth,
        inputHeight,
        1,
        data,
        outputWidth,
        outputHeight);

    std::cout<<"Saving output"<<std::endl;
    //AI generated code to export png
    FILE* fp = fopen("output.png", "wb");
    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png_infop info = png_create_info_struct(png);

    png_init_io(png, fp);

    png_set_IHDR(png, info, outputWidth, outputHeight, 8,
        PNG_COLOR_TYPE_GRAY, PNG_INTERLACE_NONE,
        PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);

    png_write_info(png, info);

    std::vector<png_bytep> rows(outputHeight);
    for (int y = 0; y < outputHeight; ++y)
        rows[y] = (png_bytep)&data[y * outputWidth];

    png_write_image(png, rows.data());
    png_write_end(png, nullptr);

    fclose(fp);

    return 0;
}