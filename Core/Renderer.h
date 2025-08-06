#pragma once

#include <assimp/scene.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#pragma comment (lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#include <iostream>

#include "Camera.h"

namespace DX11
{
    class Renderer
    {
    public:
        struct Vertex
        {
            float x, y, z;
            float u, v;
        };

        struct ConstantBuffer
        {
            DirectX::XMMATRIX worldViewProj;
        };

        bool InitD3D(HWND& hWnd, int width, int height);
        void Render(const Camera& camera) const;
        void CleanD3D() const;
        static HRESULT CompileShaderFromFile(const wchar_t* filename, const char* entryPoint, const char* target,
                                             ID3DBlob** blob);

    private:
        void CreateConstantBuffer();
        void UpdateConstantBuffer(const Camera& camera) const;
        void CreateSampler();
        static bool LoadMeshFromFBX(const std::string& filePath, std::vector<Vertex>& vertices, std::vector<uint32_t>& indices);
        static bool LoadCreateTexture(const std::string& filePath, ID3D11Device* device, ID3D11ShaderResourceView** resourceView);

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
}
