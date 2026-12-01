#pragma once

#include <DirectXMath.h>
#include "Light.h"
struct VertexShaderExternalData
{
    DirectX::XMFLOAT4X4 WorldMatrix;
    DirectX::XMFLOAT4X4 ViewMatrix;
    DirectX::XMFLOAT4X4 ProjectionMatrix;
    DirectX::XMFLOAT4X4 WorldInvTransMatrix;

    DirectX::XMFLOAT4X4 lightViewMatrix;
    DirectX::XMFLOAT4X4 lightProjMatrix;
};

struct PixelShaderExternalData
{
    DirectX::XMFLOAT4 ColorTint;
    float TotalTime;
    DirectX::XMFLOAT3 Padding;

    DirectX::XMFLOAT2 UVScale;
    DirectX::XMFLOAT2 UVOffset;

    DirectX::XMFLOAT3 cameraPosition;
    float cameraPadding;

    DirectX::XMFLOAT3 ambientColor;
    float ambientPadding;

    Light lights[MAX_LIGHTS];
};