#pragma once

#include <windows.h>

bool Gfx_Init(HWND hwnd, int width, int height);
void Gfx_Resize(int width, int height);
void Gfx_Render(float r, float g, float b, float a);
void Gfx_Shutdown();
