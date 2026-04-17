#pragma once

#include <vector>
#include <string>
#include "Pixel.h"

class Matrix
{
public:

    std::vector<Pixel> pixels;

    float translateX = 0.0f;
    float translateY = 0.0f;

    float angle = 0.0f;

    float scaleX = 1.0f;
    float scaleY = 1.0f;

    float colorR = 1.0f;
    float colorG = 1.0f;
    float colorB = 1.0f;
    float colorA = 1.0f;

    bool dirty = true;

    void AddPixel(
        float x,
        float y,
        float r,
        float g,
        float b,
        float a = 1.0f);

    bool LoadImage(const std::string& path);

    void SetColor(float r, float g, float b, float a = 1.0f);

    void Translate(float dx, float dy);

    void Rotate(float dAngle);

    void Scale(float sx, float sy);

    void Crop(
        float minX,
        float minY,
        float maxX,
        float maxY);
};
