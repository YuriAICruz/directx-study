#pragma once

#include <d3d12.h>
#include <dxgi.h>
#include <dxgi1_5.h>
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3d12.lib")

#include "../framework.h"
#include "IDevice.h"

class Graphics_DX12 : public IDevice
{
public:
    Graphics_DX12(HWND hWnd, int width, int height);
    void Render(const Camera& camera) const override;
    void CleanD3D() const override;
private:
    ID3D12Device* g_pd3dDevice = nullptr;
    IDXGIAdapter1* g_phardwareAdapter = nullptr;
    ID3D12CommandQueue* g_pcommandQueue = nullptr;
    ID3D12CommandAllocator* g_pcommandAllocator = nullptr;
    ID3D12GraphicsCommandList* g_pcommandList = nullptr;
    IDXGIFactory4* g_pdxgiFactory = nullptr;
    IDXGISwapChain3* g_pswapChain = nullptr;
    ID3D12DescriptorHeap* g_prtvHeap = nullptr;
};
