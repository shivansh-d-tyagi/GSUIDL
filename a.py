import os
import shutil
import re

# ============================================================
# MATRIX ENGINE STRUCTURE + LIBRARY EXPORT SYSTEM
# ============================================================
# This script creates a FULL development structure from your
# existing single-file engine.
#
# You requested TWO batch files:
#
#   creation.bat
#       → prepares development build (compile + run test)
#
#   library_creation.bat
#       → exports reusable library
#           dist/libMatrixEngine.a
#           dist/MatrixEngine/MatrixEngine.h
#
# Your workflow becomes:
#
#   Edit engine code
#   Run creation.bat
#   Verify behavior
#   Run library_creation.bat
#   Copy library anywhere
#
# ============================================================

ROOT = os.getcwd()
PROJECT = os.path.join(ROOT, "MatrixEngine_Project")


def mk(path):
    os.makedirs(path, exist_ok=True)


def write(path, content):
    with open(path, "w", encoding="utf-8") as f:
        f.write(content)


# ============================================================
# HEADER FILES
# ============================================================

PIXEL_H = r'''#pragma once

struct Pixel
{
    float x;
    float y;

    float r;
    float g;
    float b;
    float a;
};
'''


MATRIX_H = r'''#pragma once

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
'''


RENDERER_H = r'''#pragma once

#include <vector>

#include "Matrix.h"

bool InitRenderer(
    int width,
    int height,
    const char* title);

void Display(std::vector<Matrix*>& matrices);

bool WindowOpen();

void Shutdown();
'''


# ============================================================
# SOURCE FILES
# ============================================================

MATRIX_CPP = r'''#include "Matrix.h"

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
'''


RENDERER_CPP = r'''#include "Renderer.h"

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
'''


# ============================================================
# EXAMPLE MAIN — USES EVERY FUNCTION
# ============================================================

MAIN_CPP = r'''#include "Renderer.h"

#include <vector>

int main()
{
    InitRenderer(
        800,
        600,
        "Matrix Engine Test");

    Matrix logo;
    Matrix icon;

    logo.LoadImage("logo.png");

    logo.Translate(-0.5f, 0.0f);
    logo.Rotate(15.0f);

    logo.Scale(0.5f, 0.5f);

    logo.SetColor(
        1.0f,
        1.0f,
        1.0f);

    icon.LoadImage("icon.png");

    icon.Scale(0.5f, 0.5f);

    icon.Translate(
        0.5f,
        0.0f);

    icon.SetColor(
        0.5f,
        1.0f,
        0.5f);

    icon.Crop(
        -0.5f,
        -0.5f,
        0.5f,
        0.5f);

    std::vector<Matrix*> scene =
    {
        &logo,
        &icon
    };

    while (WindowOpen())
    {
        Display(scene);
    }

    Shutdown();

    return 0;
}
'''


# ============================================================
# BATCH FILES
# ============================================================

CREATION_BAT = r'''@echo off

echo ==============================
echo DEVELOPMENT BUILD

echo ==============================

g++ -c src\*.cpp ^
-I include ^
-I dependencies

g++ examples\main.cpp *.o ^
-I include ^
-I dependencies ^
-L dependencies\lib ^
-lglfw3 ^
-lopengl32 ^
-lgdi32 ^
-o dev_test.exe

if %errorlevel% neq 0 (
    echo BUILD FAILED
    pause
    exit /b
)

echo RUNNING TEST

dev_test.exe

pause
'''


LIBRARY_BAT = r'''@echo off

echo ==============================
echo EXPORT LIBRARY

echo ==============================

if exist dist rmdir /s /q dist

mkdir dist


echo COMPILING OBJECTS

g++ -c src\*.cpp ^
-I include ^
-I dependencies


echo CREATING STATIC LIBRARY

ar rcs dist\libMatrixEngine.a *.o


echo BUILDING SINGLE HEADER

python tools\pack_single_header.py


del *.o


echo ==============================
echo LIBRARY READY

echo ==============================

pause
'''


PACK_SCRIPT = r'''import os
import re

out_dir = "dist/MatrixEngine"

os.makedirs(out_dir, exist_ok=True)

files = []

for root, dirs, fs in os.walk("include"):
    for f in fs:
        if f.endswith(".h"):
            files.append(os.path.join(root, f))

for root, dirs, fs in os.walk("src"):
    for f in fs:
        if f.endswith(".cpp"):
            files.append(os.path.join(root, f))

code = ""

for f in files:
    txt = open(
        f,
        encoding="utf-8",
        errors="ignore").read()

    txt = re.sub(
        r'#include\\s+".*?"',
        '',
        txt)

    code += "\n// " + f + "\n"
    code += txt

open(
    out_dir + "/MatrixEngine.h",
    "w",
    encoding="utf-8"
).write(
    "#pragma once\n"
    + code
)

print("Single header created")
'''


# ============================================================
# CREATE PROJECT
# ============================================================

mk(PROJECT)

for f in [
    "src",
    "include",
    "examples",
    "tools",
    "dist"
]:
    mk(os.path.join(PROJECT, f))


write(PROJECT + "/include/Pixel.h", PIXEL_H)
write(PROJECT + "/include/Matrix.h", MATRIX_H)
write(PROJECT + "/include/Renderer.h", RENDERER_H)

write(PROJECT + "/src/Matrix.cpp", MATRIX_CPP)
write(PROJECT + "/src/Renderer.cpp", RENDERER_CPP)

write(PROJECT + "/examples/main.cpp", MAIN_CPP)

write(PROJECT + "/creation.bat", CREATION_BAT)
write(PROJECT + "/library_creation.bat", LIBRARY_BAT)

write(
    PROJECT
    + "/tools/pack_single_header.py",
    PACK_SCRIPT)


print("\nSYSTEM READY")
print("\nUse:")
print(" creation.bat")
print(" library_creation.bat")
