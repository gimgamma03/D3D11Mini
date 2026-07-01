#pragma once

#include <d3d11.h>

bool Texture_LoadFromFile(ID3D11Device* device, const wchar_t* path, ID3D11ShaderResourceView** outSrv);
bool Texture_CreateCheckerboard(ID3D11Device* device, ID3D11ShaderResourceView** outSrv);
