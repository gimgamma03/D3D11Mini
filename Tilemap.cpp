#include "Tilemap.h"

#include "Sprite.h"

#include <windows.h>

namespace
{
    constexpr int kMapCols = 18;
    constexpr int kMapRows = 10;

    // 0 = empty, 1 = solid tile. row 0 is bottom (single floor row).
    static const int gMap[kMapRows][kMapCols] = {
        { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    };

    constexpr float kGravity = -4.5f;
    constexpr float kMoveSpeed = 1.4f;
    // floor(top -0.8) -> first platform(top -0.2) needs ~0.6 NDC rise; give extra margin for landing.
    constexpr float kJumpSpeed = 2.9f;

    float Clamp(float value, float minV, float maxV)
    {
        if (value < minV) return minV;
        if (value > maxV) return maxV;
        return value;
    }

    float TileWidth()
    {
        return 2.0f / static_cast<float>(kMapCols);
    }

    float TileHeight()
    {
        return 2.0f / static_cast<float>(kMapRows);
    }

    bool IsSolidTile(int col, int row)
    {
        if (col < 0 || col >= kMapCols || row < 0 || row >= kMapRows)
        {
            return false;
        }

        return gMap[row][col] != 0;
    }

    void TileCenter(int col, int row, float& outX, float& outY)
    {
        const float tileW = TileWidth();
        const float tileH = TileHeight();
        outX = -1.0f + (static_cast<float>(col) + 0.5f) * tileW;
        outY = -1.0f + (static_cast<float>(row) + 0.5f) * tileH;
    }

    struct Aabb
    {
        float minX;
        float minY;
        float maxX;
        float maxY;
    };

    Aabb MakePlayerAabb(const PlayerState& player)
    {
        Aabb box = {};
        box.minX = player.x - player.halfX;
        box.minY = player.y - player.halfY;
        box.maxX = player.x + player.halfX;
        box.maxY = player.y + player.halfY;
        return box;
    }

    Aabb MakeTileAabb(int col, int row)
    {
        float centerX = 0.0f;
        float centerY = 0.0f;
        TileCenter(col, row, centerX, centerY);

        const float halfW = TileWidth() * 0.5f;
        const float halfH = TileHeight() * 0.5f;

        Aabb box = {};
        box.minX = centerX - halfW;
        box.minY = centerY - halfH;
        box.maxX = centerX + halfW;
        box.maxY = centerY + halfH;
        return box;
    }

    bool Overlaps(const Aabb& a, const Aabb& b)
    {
        if (a.maxX <= b.minX) return false;
        if (a.minX >= b.maxX) return false;
        if (a.maxY <= b.minY) return false;
        if (a.minY >= b.maxY) return false;
        return true;
    }

    void ResolveAxis(PlayerState& player, float delta, bool axisX)
    {
        if (delta == 0.0f)
        {
            return;
        }

        if (axisX)
        {
            player.x += delta;
        }
        else
        {
            player.y += delta;
        }

        Aabb playerBox = MakePlayerAabb(player);

        for (int row = 0; row < kMapRows; ++row)
        {
            for (int col = 0; col < kMapCols; ++col)
            {
                if (!IsSolidTile(col, row))
                {
                    continue;
                }

                const Aabb tileBox = MakeTileAabb(col, row);
                if (!Overlaps(playerBox, tileBox))
                {
                    continue;
                }

                if (axisX)
                {
                    if (delta > 0.0f)
                    {
                        player.x = tileBox.minX - player.halfX;
                    }
                    else
                    {
                        player.x = tileBox.maxX + player.halfX;
                    }
                    player.vx = 0.0f;
                }
                else
                {
                    if (delta > 0.0f)
                    {
                        player.y = tileBox.minY - player.halfY;
                        player.vy = 0.0f;
                    }
                    else
                    {
                        player.y = tileBox.maxY + player.halfY;
                        player.vy = 0.0f;
                        player.grounded = true;
                    }
                }

                playerBox = MakePlayerAabb(player);
            }
        }
    }
}

bool Tilemap_Init(ID3D11Device* device, const wchar_t* tileTexturePath)
{
    return Sprite_LoadTileTexture(device, tileTexturePath);
}

void Tilemap_Shutdown()
{
    Sprite_UnloadTileTexture();
}

void Tilemap_UpdatePlayer(PlayerState& player, float deltaTime)
{
    const bool wasGrounded = player.grounded;
    player.grounded = false;

    const bool moveLeft = (GetAsyncKeyState('A') & 0x8000) != 0;
    const bool moveRight = (GetAsyncKeyState('D') & 0x8000) != 0;
    const bool jumpHeld = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;

    static bool prevJumpHeld = false;
    const bool jumpPressed = jumpHeld && !prevJumpHeld;
    prevJumpHeld = jumpHeld;

    player.vx = 0.0f;
    if (moveLeft) player.vx -= kMoveSpeed;
    if (moveRight) player.vx += kMoveSpeed;

    if (jumpPressed && wasGrounded)
    {
        player.vy = kJumpSpeed;
    }

    player.vy += kGravity * deltaTime;

    const float dx = player.vx * deltaTime;
    const float dy = player.vy * deltaTime;

    ResolveAxis(player, dx, true);
    ResolveAxis(player, dy, false);

    const float minX = -1.0f + player.halfX;
    const float maxX = 1.0f - player.halfX;
    const float minY = -1.0f + player.halfY;
    const float maxY = 1.0f - player.halfY;

    player.x = Clamp(player.x, minX, maxX);
    player.y = Clamp(player.y, minY, maxY);
}

void Tilemap_Draw(ID3D11DeviceContext* context)
{
    if (!context)
    {
        return;
    }

    // Draw slightly smaller than collision cells so bricks read smaller vs the player.
    constexpr float kTileDrawScale = 0.82f;
    const float halfW = TileWidth() * 0.5f * kTileDrawScale;
    const float halfH = TileHeight() * 0.5f * kTileDrawScale;

    for (int row = 0; row < kMapRows; ++row)
    {
        for (int col = 0; col < kMapCols; ++col)
        {
            if (!IsSolidTile(col, row))
            {
                continue;
            }

            float centerX = 0.0f;
            float centerY = 0.0f;
            TileCenter(col, row, centerX, centerY);
            Sprite_DrawTile(context, centerX, centerY, halfW, halfH);
        }
    }
}

int Tilemap_Cols()
{
    return kMapCols;
}

int Tilemap_Rows()
{
    return kMapRows;
}
