#include "Matrix.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>

void Matrix::AddPixel(
    float x,
    float y,
    float r,
    float g,
    float b,
    float a)
{
    Pixel p;

    p.x = x;
    p.y = y;

    p.r = r;
    p.g = g;
    p.b = b;
    p.a = a;

    pixels.push_back(p);

    dirty = true;
}


bool Matrix::LoadImage(const std::string& path)
{
    int width;
    int height;
    int channels;

    unsigned char* data = stbi_load(
        path.c_str(),
        &width,
        &height,
        &channels,
        4);

    if (!data)
    {
        std::cout
            << "Failed to load image"
            << std::endl;

        return false;
    }

    pixels.clear();

    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            int index =
                (y * width + x) * 4;

            unsigned char r =
                data[index + 0];

            unsigned char g =
                data[index + 1];

            unsigned char b =
                data[index + 2];

            unsigned char a =
                data[index + 3];

            if (a == 0)
                continue;

            Pixel p;

            p.x =
                (float)x / width * 2.0f - 1.0f;

            p.y =
                (float)y / height * 2.0f - 1.0f;

            p.r = r / 255.0f;
            p.g = g / 255.0f;
            p.b = b / 255.0f;
            p.a = a / 255.0f;

            pixels.push_back(p);
        }
    }

    stbi_image_free(data);

    dirty = true;

    std::cout
        << "Loaded pixels: "
        << pixels.size()
        << std::endl;

    return true;
}


void Matrix::SetColor(
    float r,
    float g,
    float b,
    float a)
{
    colorR = r;
    colorG = g;
    colorB = b;
    colorA = a;
}


void Matrix::Translate(
    float dx,
    float dy)
{
    translateX += dx;
    translateY += dy;
}


void Matrix::Rotate(
    float dAngle)
{
    angle += dAngle;
}


void Matrix::Scale(
    float sx,
    float sy)
{
    scaleX *= sx;
    scaleY *= sy;
}


void Matrix::Crop(
    float minX,
    float minY,
    float maxX,
    float maxY)
{
    std::vector<Pixel> result;

    for (auto& p : pixels)
    {
        if (p.x >= minX &&
            p.x <= maxX &&
            p.y >= minY &&
            p.y <= maxY)
        {
            result.push_back(p);
        }
    }

    pixels = result;

    dirty = true;
}
