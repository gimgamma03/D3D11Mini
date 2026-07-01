#pragma once

#include <d3d11.h>

struct ID3D11Device;
struct ID3D11DeviceContext;

bool Sprite_Init(ID3D11Device* device, const wchar_t* shaderHlslPath, const wchar_t* texturePath);
bool Sprite_LoadTileTexture(ID3D11Device* device, const wchar_t* texturePath);
bool Sprite_LoadBackgroundTexture(ID3D11Device* device, const wchar_t* texturePath);
void Sprite_UnloadTileTexture();
void Sprite_UnloadBackgroundTexture();
void Sprite_SetTransform(float offsetX, float offsetY, float scaleX, float scaleY);
void Sprite_DrawBackground(ID3D11DeviceContext* context);
void Sprite_Draw(ID3D11DeviceContext* context);
void Sprite_DrawTile(ID3D11DeviceContext* context, float centerX, float centerY, float halfW, float halfH);
void Sprite_Shutdown();
