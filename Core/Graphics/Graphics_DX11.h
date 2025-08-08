#pragma once

#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>

#include "IDevice.h"
#pragma comment (lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

class Graphics_DX11 : public IDevice
{
public:
    struct ConstantBuffer
    {
        DirectX::XMMATRIX worldViewProj;
    };

    Graphics_DX11(HWND hWnd, int width, int height);
    void Render(const Camera& camera) const override;
    void CleanD3D() const override;

protected:
    static HRESULT CompileShaderFromFile(const wchar_t* filename, const char* entryPoint, const char* target,
                                         ID3DBlob** blob);
    void CreateConstantBuffer() override;
    void UpdateConstantBuffer(const Camera& camera) const override;
    void CreateSampler() override;

private:
    bool LoadCreateTexture(const std::string& filePath);
private:
    D3D_FEATURE_LEVEL g_featureLevel;
    ID3D11Device* g_pd3dDevice = nullptr;
    ID3D11DeviceContext* g_pImmediateContext = nullptr;
    IDXGISwapChain* g_pSwapChain = nullptr;
    ID3D11RenderTargetView* g_pRenderTargetView = nullptr;

    ID3D11Buffer* g_pVertexBuffer = nullptr;
    ID3D11Buffer* g_pIndexBuffer = nullptr;
    ID3D11Buffer* g_pConstantBuffer = nullptr;

    ID3D11ShaderResourceView* g_pTextureRV = nullptr;
    ID3D11SamplerState* g_pSamplerLinear = nullptr;

    UINT g_indexCount = 0;
    ID3D11InputLayout* g_pInputLayout = nullptr;
    ID3D11VertexShader* g_pVertexShader = nullptr;
    ID3D11PixelShader* g_pPixelShader = nullptr;

    std::vector<Vertex> m_meshVertices;
    std::vector<uint32_t> m_meshIndices;
};
