#pragma once

#include <d3d12.h>
#include <dxgi.h>
#include <dxgi1_5.h>
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3d12.lib")

#include <DirectXMath.h>

#include "../framework.h"
#include "IDevice.h"

class Graphics_DX12 : public IDevice
{
public:
    struct alignas(256) ConstantBufferData
    {
        DirectX::XMMATRIX modelViewProj;
    };

    Graphics_DX12(HWND hWnd, int width, int height);
    void Render(const Camera& camera) const override;
    void CleanD3D() const override;
protected:
    void UpdateConstantBuffer(const Camera& camera) const override;
    bool LoadCreateTexture(const std::string& filePath);
private:
    static bool CompileShaders(ID3DBlob** vertexShaderBlob, ID3DBlob** pixelShaderBlob);
    bool CreateDevice();
    bool CreateFence();
    bool CreateCommands();
    bool CreateSwapChain(HWND hWnd, int width, int height, const UINT frameCount);
    bool CreateDescriptorHeaps(const UINT& frameCount);
    bool CreateRootSignature();
    bool CreatePipelineState();
    bool CloseCommandList() const;
    bool WaitForPreviousFrame() const;
    bool ResetCommands() const;
    void CreateVertexAndIndexView(UINT vertexBufferSize, UINT indexBufferSize);
    bool CreateConstantBuffers();
    bool CreateVertexIndexBuffers();

private:
    ID3D12Device* g_pd3dDevice = nullptr;
    ID3D12Fence* g_pfence = nullptr;
    IDXGIAdapter1* g_phardwareAdapter = nullptr;
    ID3D12CommandQueue* g_pcommandQueue = nullptr;
    ID3D12CommandAllocator* g_pcommandAllocator = nullptr;
    ID3D12GraphicsCommandList* g_pcommandList = nullptr;
    IDXGIFactory4* g_pdxgiFactory = nullptr;
    IDXGISwapChain3* g_pswapChain = nullptr;
    ID3D12DescriptorHeap* g_prtvHeap = nullptr;
    ID3D12DescriptorHeap* g_pCbvSrvHeap = nullptr;
    ID3D12DescriptorHeap* g_pSamplerHeap = nullptr;
    ID3D12RootSignature* g_prootSignature = nullptr;
    ID3D12PipelineState* g_ppipelineState = nullptr;

    ID3D12Resource* g_pvertexBuffer = nullptr;
    ID3D12Resource* g_pvertexBufferUpload = nullptr;
    ID3D12Resource* g_pindexBuffer = nullptr;
    ID3D12Resource* g_pindexBufferUpload = nullptr;
    ID3D12Resource* g_pTexture = nullptr;
    ID3D12Resource* g_pTextureUploadHeap = nullptr;

    ID3D12Resource* g_pConstantBuffer = nullptr;
    mutable UINT8* g_pConstantBufferDataBegin = nullptr;

    D3D12_VIEWPORT g_viewport;
    mutable UINT64 g_fenceValue = 0;
    HANDLE g_fenceEvent;
    std::vector<Vertex> m_meshVertices;
    std::vector<uint32_t> m_meshIndices;
    D3D12_VERTEX_BUFFER_VIEW g_vertexBufferView;
    D3D12_INDEX_BUFFER_VIEW g_indexBufferView;

    static const UINT frameCount = 2;
    ID3D12Resource* g_pRenderTargets[frameCount];
    
    mutable UINT m_frameIndex;
    UINT m_rtvDescriptorSize;
    UINT m_cbvSrvDescriptorSize;
};
