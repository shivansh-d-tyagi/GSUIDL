#pragma once

// include\Matrix.h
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

// include\Pixel.h
#pragma once

struct Pixel
{
    float x;
    float y;

    float r;
    float g;
    float b;
    float a;
};

// include\Renderer.h
#pragma once

#include <vector>

#include "Matrix.h"

bool InitRenderer(
    int width,
    int height,
    const char* title);

void Display(std::vector<Matrix*>& matrices);

bool WindowOpen();

void Shutdown();

// src\Matrix.cpp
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

// src\Renderer.cpp
#include "Renderer.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <cmath>

static GLuint gProgram = 0;
static GLuint gBatchVAO = 0;
static GLuint gBatchVBO = 0;

static std::vector<Pixel> gBatchPixels;

static GLFWwindow* window = nullptr;


static GLuint CompileShader(
    GLenum type,
    const char* src)
{
    GLuint shader = glCreateShader(type);

    glShaderSource(
        shader,
        1,
        &src,
        nullptr);

    glCompileShader(shader);

    return shader;
}


static GLuint CreateProgram(
    const char* vs,
    const char* fs)
{
    GLuint v = CompileShader(
        GL_VERTEX_SHADER,
        vs);

    GLuint f = CompileShader(
        GL_FRAGMENT_SHADER,
        fs);

    GLuint program =
        glCreateProgram();

    glAttachShader(program, v);
    glAttachShader(program, f);

    glLinkProgram(program);

    glDeleteShader(v);
    glDeleteShader(f);

    return program;
}


bool InitRenderer(
    int width,
    int height,
    const char* title)
{
    if (!glfwInit())
        return false;

    window = glfwCreateWindow(
        width,
        height,
        title,
        nullptr,
        nullptr);

    glfwMakeContextCurrent(window);

    if (!gladLoadGL())
        return false;

    const char* vs =
        "#version 330 core\n"
        "layout(location=0) in vec2 position;"
        "layout(location=1) in vec4 color;"
        "out vec4 vColor;"
        "void main(){"
        "gl_Position=vec4(position,0,1);"
        "vColor=color;}";

    const char* fs =
        "#version 330 core\n"
        "in vec4 vColor;"
        "out vec4 FragColor;"
        "void main(){"
        "FragColor=vColor;}";

    gProgram =
        CreateProgram(vs, fs);

    return true;
}


bool WindowOpen()
{
    return !glfwWindowShouldClose(window);
}


static void BeginBatch()
{
    gBatchPixels.clear();
}


static void Submit(Matrix* m)
{
    float rad =
        m->angle * 3.1415926f / 180.0f;

    float c = std::cos(rad);
    float s = std::sin(rad);

    for (auto& p : m->pixels)
    {
        Pixel out = p;

        float x = p.x * m->scaleX;
        float y = p.y * m->scaleY;

        float rx = x * c - y * s;
        float ry = x * s + y * c;

        out.x = rx + m->translateX;
        out.y = ry + m->translateY;

        out.r *= m->colorR;
        out.g *= m->colorG;
        out.b *= m->colorB;
        out.a *= m->colorA;

        gBatchPixels.push_back(out);
    }
}


static void EndBatch()
{
    if (gBatchVAO == 0)
    {
        glGenVertexArrays(
            1,
            &gBatchVAO);

        glGenBuffers(
            1,
            &gBatchVBO);
    }

    glBindVertexArray(gBatchVAO);

    glBindBuffer(
        GL_ARRAY_BUFFER,
        gBatchVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        gBatchPixels.size()
        * sizeof(Pixel),
        gBatchPixels.data(),
        GL_DYNAMIC_DRAW);

    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Pixel),
        (void*)0);

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1,
        4,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Pixel),
        (void*)(2 * sizeof(float)));

    glEnableVertexAttribArray(1);

    glDrawArrays(
        GL_POINTS,
        0,
        (GLsizei)
        gBatchPixels.size());
}


void Display(
    std::vector<Matrix*>& matrices)
{
    glClearColor(
        0.0f,
        0.2f,
        0.0f,
        1.0f);

    glClear(
        GL_COLOR_BUFFER_BIT);

    glUseProgram(gProgram);

    BeginBatch();

    for (auto m : matrices)
    {
        Submit(m);
    }

    EndBatch();

    glfwSwapBuffers(window);
    glfwPollEvents();
}


void Shutdown()
{
    glfwTerminate();
}
