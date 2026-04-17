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
