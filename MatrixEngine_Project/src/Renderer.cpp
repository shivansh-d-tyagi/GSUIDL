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
