#pragma once

struct ID3D11Device;
struct ID3D11DeviceContext;

struct PlayerState
{
    float x;
    float y;
    float halfX;
    float halfY;
    float vx;
    float vy;
    bool grounded;
};

bool Tilemap_Init(ID3D11Device* device, const wchar_t* tileTexturePath);
void Tilemap_Shutdown();
void Tilemap_UpdatePlayer(PlayerState& player, float deltaTime);
void Tilemap_Draw(ID3D11DeviceContext* context);
int Tilemap_Cols();
int Tilemap_Rows();
