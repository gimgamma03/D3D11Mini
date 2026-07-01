#include "Sprite.h"
#include "TextureLoader.h"

#include <d3dcompiler.h>
#include <directxmath.h>
#include <fstream>
#include <string>
#include <vector>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;
using namespace DirectX;

struct SpriteVertex
{
    XMFLOAT3 pos;
    XMFLOAT2 uv;
};

struct SpriteConstants
{
    XMFLOAT2 offset;
    XMFLOAT2 scale;
    XMFLOAT4 tint;
};

static ComPtr<ID3D11VertexShader> g_vertexShader;
static ComPtr<ID3D11PixelShader> g_pixelShader;
static ComPtr<ID3D11InputLayout> g_inputLayout;
static ComPtr<ID3D11Buffer> g_vertexBuffer;
static ComPtr<ID3D11Buffer> g_indexBuffer;
static ComPtr<ID3D11Buffer> g_constantBuffer;
static ComPtr<ID3D11ShaderResourceView> g_textureSrv;
static ComPtr<ID3D11SamplerState> g_sampler;
static ComPtr<ID3D11BlendState> g_blendState;
static ComPtr<ID3D11RasterizerState> g_rasterizerState;
static ComPtr<ID3D11DepthStencilState> g_depthOff;
static ComPtr<ID3D11ShaderResourceView> g_tileTextureSrv;
static ComPtr<ID3D11ShaderResourceView> g_backgroundTextureSrv;
static XMFLOAT2 g_spriteOffset = XMFLOAT2(0.0f, 0.0f);
static XMFLOAT2 g_spriteScale = XMFLOAT2(0.4f, 0.4f);

static bool CompileShaderFromFile(const wchar_t* path, const char* entry, const char* target, ID3DBlob** blob)
{
    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#if defined(_DEBUG)
    flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

    ComPtr<ID3DBlob> errorBlob;
    const HRESULT hr = D3DCompileFromFile(
        path,
        nullptr,
        D3D_COMPILE_STANDARD_FILE_INCLUDE,
        entry,
        target,
        flags,
        0,
        blob,
        &errorBlob);

    if (FAILED(hr))
    {
        if (errorBlob)
        {
            OutputDebugStringA(static_cast<const char*>(errorBlob->GetBufferPointer()));
        }
        return false;
    }

    return true;
}

static bool CreateQuadBuffers(ID3D11Device* device)
{
    // Unit quad centered at origin (-0.5 .. 0.5). Scale/offset in shader CB.
    const SpriteVertex vertices[] = {
        { XMFLOAT3(-0.5f, -0.5f, 0.0f), XMFLOAT2(0.0f, 1.0f) },
        { XMFLOAT3(-0.5f,  0.5f, 0.0f), XMFLOAT2(0.0f, 0.0f) },
        { XMFLOAT3( 0.5f,  0.5f, 0.0f), XMFLOAT2(1.0f, 0.0f) },
        { XMFLOAT3( 0.5f, -0.5f, 0.0f), XMFLOAT2(1.0f, 1.0f) },
    };

    const uint16_t indices[] = { 0, 1, 2, 0, 2, 3 };

    D3D11_BUFFER_DESC vbDesc = {};
    vbDesc.Usage = D3D11_USAGE_DEFAULT;
    vbDesc.ByteWidth = sizeof(vertices);
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vbData = {};
    vbData.pSysMem = vertices;
    if (FAILED(device->CreateBuffer(&vbDesc, &vbData, &g_vertexBuffer)))
    {
        return false;
    }

    D3D11_BUFFER_DESC ibDesc = {};
    ibDesc.Usage = D3D11_USAGE_DEFAULT;
    ibDesc.ByteWidth = sizeof(indices);
    ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA ibData = {};
    ibData.pSysMem = indices;
    if (FAILED(device->CreateBuffer(&ibDesc, &ibData, &g_indexBuffer)))
    {
        return false;
    }

    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.Usage = D3D11_USAGE_DEFAULT;
    cbDesc.ByteWidth = sizeof(SpriteConstants);
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    return SUCCEEDED(device->CreateBuffer(&cbDesc, nullptr, &g_constantBuffer));
}

bool Sprite_Init(ID3D11Device* device, const wchar_t* shaderHlslPath, const wchar_t* texturePath)
{
    if (!device || !shaderHlslPath)
    {
        return false;
    }

    ComPtr<ID3DBlob> vsBlob;
    ComPtr<ID3DBlob> psBlob;
    if (!CompileShaderFromFile(shaderHlslPath, "VSMain", "vs_5_0", &vsBlob))
    {
        return false;
    }
    if (!CompileShaderFromFile(shaderHlslPath, "PSMain", "ps_5_0", &psBlob))
    {
        return false;
    }

    if (FAILED(device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g_vertexShader)))
    {
        return false;
    }
    if (FAILED(device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_pixelShader)))
    {
        return false;
    }

    const D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };

    if (FAILED(device->CreateInputLayout(layout, 2, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &g_inputLayout)))
    {
        return false;
    }

    if (!CreateQuadBuffers(device))
    {
        return false;
    }

    if (!Texture_LoadFromFile(device, texturePath, &g_textureSrv))
    {
        if (!Texture_CreateCheckerboard(device, &g_textureSrv))
        {
            return false;
        }
    }

    D3D11_SAMPLER_DESC sampDesc = {};
    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.MaxLOD = D3D11_FLOAT32_MAX;
    if (FAILED(device->CreateSamplerState(&sampDesc, &g_sampler)))
    {
        return false;
    }

    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (FAILED(device->CreateBlendState(&blendDesc, &g_blendState)))
    {
        return false;
    }

    D3D11_RASTERIZER_DESC rasterDesc = {};
    rasterDesc.FillMode = D3D11_FILL_SOLID;
    rasterDesc.CullMode = D3D11_CULL_NONE;
    rasterDesc.DepthClipEnable = TRUE;
    if (FAILED(device->CreateRasterizerState(&rasterDesc, &g_rasterizerState)))
    {
        return false;
    }

    D3D11_DEPTH_STENCIL_DESC depthDesc = {};
    depthDesc.DepthEnable = FALSE;
    if (FAILED(device->CreateDepthStencilState(&depthDesc, &g_depthOff)))
    {
        return false;
    }

    return true;
}

void Sprite_SetTransform(float offsetX, float offsetY, float scaleX, float scaleY)
{
    g_spriteOffset = XMFLOAT2(offsetX, offsetY);
    g_spriteScale = XMFLOAT2(scaleX, scaleY);
}

bool Sprite_LoadTileTexture(ID3D11Device* device, const wchar_t* texturePath)
{
    if (!device)
    {
        return false;
    }

    g_tileTextureSrv.Reset();
    if (!Texture_LoadFromFile(device, texturePath, &g_tileTextureSrv))
    {
        if (!Texture_CreateCheckerboard(device, &g_tileTextureSrv))
        {
            return false;
        }
    }

    return true;
}

void Sprite_UnloadTileTexture()
{
    g_tileTextureSrv.Reset();
}

bool Sprite_LoadBackgroundTexture(ID3D11Device* device, const wchar_t* texturePath)
{
    if (!device)
    {
        return false;
    }

    g_backgroundTextureSrv.Reset();
    if (!Texture_LoadFromFile(device, texturePath, &g_backgroundTextureSrv))
    {
        return false;
    }

    return true;
}

void Sprite_UnloadBackgroundTexture()
{
    g_backgroundTextureSrv.Reset();
}

static void BindSpritePipeline(ID3D11DeviceContext* context, ID3D11ShaderResourceView* textureSrv)
{
    const UINT stride = sizeof(SpriteVertex);
    const UINT offset = 0;
    ID3D11Buffer* vb = g_vertexBuffer.Get();
    context->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
    context->IASetIndexBuffer(g_indexBuffer.Get(), DXGI_FORMAT_R16_UINT, 0);
    context->IASetInputLayout(g_inputLayout.Get());
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    ID3D11Buffer* cb = g_constantBuffer.Get();
    context->VSSetShader(g_vertexShader.Get(), nullptr, 0);
    context->VSSetConstantBuffers(0, 1, &cb);
    context->PSSetShader(g_pixelShader.Get(), nullptr, 0);
    context->PSSetConstantBuffers(0, 1, &cb);
    context->PSSetShaderResources(0, 1, &textureSrv);
    context->PSSetSamplers(0, 1, g_sampler.GetAddressOf());

    context->OMSetBlendState(g_blendState.Get(), nullptr, 0xFFFFFFFF);
    context->OMSetDepthStencilState(g_depthOff.Get(), 0);
    context->RSSetState(g_rasterizerState.Get());
}

static void DrawSpriteQuad(
    ID3D11DeviceContext* context,
    float centerX,
    float centerY,
    float halfW,
    float halfH,
    const XMFLOAT4& tint,
    ID3D11ShaderResourceView* textureSrv)
{
    if (!context || !textureSrv)
    {
        return;
    }

    BindSpritePipeline(context, textureSrv);

    const SpriteConstants constants = {
        XMFLOAT2(centerX, centerY),
        XMFLOAT2(halfW * 2.0f, halfH * 2.0f),
        tint,
    };
    context->UpdateSubresource(g_constantBuffer.Get(), 0, nullptr, &constants, 0, 0);
    context->DrawIndexed(6, 0, 0);
}

void Sprite_DrawTile(ID3D11DeviceContext* context, float centerX, float centerY, float halfW, float halfH)
{
    if (!g_tileTextureSrv)
    {
        return;
    }

    DrawSpriteQuad(context, centerX, centerY, halfW, halfH, XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f), g_tileTextureSrv.Get());
}

void Sprite_DrawBackground(ID3D11DeviceContext* context)
{
    if (!g_backgroundTextureSrv)
    {
        return;
    }

    DrawSpriteQuad(context, 0.0f, 0.0f, 1.0f, 1.0f, XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f), g_backgroundTextureSrv.Get());
}

void Sprite_Draw(ID3D11DeviceContext* context)
{
    if (!context || !g_vertexShader || !g_textureSrv)
    {
        return;
    }

    DrawSpriteQuad(
        context,
        g_spriteOffset.x,
        g_spriteOffset.y,
        g_spriteScale.x * 0.5f,
        g_spriteScale.y * 0.5f,
        XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f),
        g_textureSrv.Get());
}

void Sprite_Shutdown()
{
    Sprite_UnloadTileTexture();
    Sprite_UnloadBackgroundTexture();

    g_spriteOffset = XMFLOAT2(0.0f, 0.0f);
    g_spriteScale = XMFLOAT2(0.4f, 0.4f);

    g_depthOff.Reset();
    g_rasterizerState.Reset();
    g_blendState.Reset();
    g_sampler.Reset();
    g_textureSrv.Reset();
    g_constantBuffer.Reset();
    g_indexBuffer.Reset();
    g_vertexBuffer.Reset();
    g_inputLayout.Reset();
    g_pixelShader.Reset();
    g_vertexShader.Reset();
}
