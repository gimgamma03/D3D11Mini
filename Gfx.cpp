#include "Gfx.h"

#include "Sprite.h"
#include "Tilemap.h"

#include <d3d11.h>
#include <dxgi.h>
#include <objbase.h>
#include <string>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

static ComPtr<ID3D11Device> g_device;
static ComPtr<ID3D11DeviceContext> g_context;
static ComPtr<IDXGISwapChain> g_swapChain;
static ComPtr<ID3D11RenderTargetView> g_rtv;
static int g_width = 0;
static int g_height = 0;
static bool g_spriteReady = false;
static bool g_tilemapReady = false;
static bool g_backgroundReady = false;

static std::wstring GetExeDirectory()
{
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring full(path);
    const size_t slash = full.find_last_of(L"\\/");
    if (slash == std::wstring::npos)
    {
        return L"";
    }
    return full.substr(0, slash + 1);
}

static void CreateRenderTarget()
{
    ComPtr<ID3D11Texture2D> backBuffer;
    if (FAILED(g_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))))
    {
        return;
    }

    g_device->CreateRenderTargetView(backBuffer.Get(), nullptr, &g_rtv);
}

static void ReleaseRenderTarget()
{
    g_rtv.Reset();
}

static bool InitSpritePipeline()
{
    const std::wstring base = GetExeDirectory();
    const std::wstring shaderPath = base + L"shaders\\Sprite.hlsl";
    const std::wstring playerTexturePath =
        base + L"assets\\Sprites\\Characters\\Default\\character_beige_idle.png";
    const std::wstring tileTexturePath =
        base + L"assets\\Sprites\\Tiles\\Default\\terrain_dirt_block.png";
    const std::wstring backgroundTexturePath =
        base + L"assets\\Sprites\\Backgrounds\\Default\\background_color_trees.png";

    g_spriteReady = Sprite_Init(g_device.Get(), shaderPath.c_str(), playerTexturePath.c_str());
    if (!g_spriteReady)
    {
        return false;
    }

    g_tilemapReady = Tilemap_Init(g_device.Get(), tileTexturePath.c_str());
    g_backgroundReady = Sprite_LoadBackgroundTexture(g_device.Get(), backgroundTexturePath.c_str());
    return g_tilemapReady;
}

bool Gfx_Init(HWND hwnd, int width, int height)
{
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    g_width = width;
    g_height = height;

    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = static_cast<UINT>(width);
    sd.BufferDesc.Height = static_cast<UINT>(height);
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0 };
    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;

    const HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        levels,
        1,
        D3D11_SDK_VERSION,
        &sd,
        &g_swapChain,
        &g_device,
        &featureLevel,
        &g_context);

    if (FAILED(hr))
    {
        return false;
    }

    CreateRenderTarget();
    if (!g_rtv)
    {
        return false;
    }

    return InitSpritePipeline();
}

void Gfx_Resize(int width, int height)
{
    if (!g_swapChain || width <= 0 || height <= 0)
    {
        return;
    }

    g_width = width;
    g_height = height;

    ReleaseRenderTarget();
    g_context->OMSetRenderTargets(0, nullptr, nullptr);
    g_swapChain->ResizeBuffers(0, static_cast<UINT>(width), static_cast<UINT>(height), DXGI_FORMAT_UNKNOWN, 0);
    CreateRenderTarget();
}

void Gfx_Render(float r, float g, float b, float a)
{
    if (!g_context || !g_rtv)
    {
        return;
    }

    const float clearColor[4] = { r, g, b, a };
    g_context->OMSetRenderTargets(1, g_rtv.GetAddressOf(), nullptr);

    D3D11_VIEWPORT viewport = {};
    viewport.Width = static_cast<float>(g_width);
    viewport.Height = static_cast<float>(g_height);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    g_context->RSSetViewports(1, &viewport);

    g_context->ClearRenderTargetView(g_rtv.Get(), clearColor);

    if (g_spriteReady)
    {
        if (g_backgroundReady)
        {
            Sprite_DrawBackground(g_context.Get());
        }

        if (g_tilemapReady)
        {
            Tilemap_Draw(g_context.Get());
        }

        Sprite_Draw(g_context.Get());
    }

    g_swapChain->Present(1, 0);
}

void Gfx_Shutdown()
{
    Tilemap_Shutdown();
    g_tilemapReady = false;

    Sprite_Shutdown();
    g_spriteReady = false;

    ReleaseRenderTarget();
    g_swapChain.Reset();
    g_context.Reset();
    g_device.Reset();
    g_width = 0;
    g_height = 0;

    CoUninitialize();
}
