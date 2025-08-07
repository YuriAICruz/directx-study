#include "Graphics_DX12.h"

#include <d3d12.h>
#include <dxgi.h>
#include <wrl.h>

Graphics_DX12::Graphics_DX12(HWND hWnd, int width, int height)
{
    if (FAILED(D3D12CreateDevice(
        nullptr,
        D3D_FEATURE_LEVEL_11_0,
        IID_PPV_ARGS(&g_pd3dDevice)
    )))
    {
        MessageBoxA(nullptr, "Failed to Create Device", "Error", MB_OK);
        return;
    }

    D3D12_COMMAND_QUEUE_DESC queueDesc = {};
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

    if (FAILED(g_pd3dDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&g_pcommandQueue))))
    {
        MessageBoxA(nullptr, "Failed to Create Command Queue", "Error", MB_OK);
        return;
    }

    if (FAILED(g_pd3dDevice->CreateCommandAllocator(
        D3D12_COMMAND_LIST_TYPE_DIRECT,
        IID_PPV_ARGS(&g_pcommandAllocator)
    )))
    {
        MessageBoxA(nullptr, "Failed to Create Command Allocator", "Error", MB_OK);
        return;
    }

    if (FAILED(g_pd3dDevice->CreateCommandList(
        0, // Node mask (for single-GPU, use 0)
        D3D12_COMMAND_LIST_TYPE_DIRECT,
        g_pcommandAllocator,
        nullptr,
        IID_PPV_ARGS(&g_pcommandList)
    )))
    {
        MessageBoxA(nullptr, "Failed to Create Command List", "Error", MB_OK);
        return;
    }

    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&g_pdxgiFactory))))
    {
        MessageBoxA(nullptr, "Failed to Create DXGI Factory", "Error", MB_OK);
        return;
    }

    DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
    swapChainDesc.BufferCount = 2;
    swapChainDesc.Width = width;
    swapChainDesc.Height = height;
    swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDesc.SampleDesc.Count = 1;

    IDXGISwapChain1* swapChain1;
    if (FAILED(g_pdxgiFactory->CreateSwapChainForHwnd(
        g_pcommandQueue,
        hWnd,
        &swapChainDesc,
        nullptr,
        nullptr,
        &swapChain1
    )))
    {
        MessageBoxA(nullptr, "Failed to Create Swap Chain", "Error", MB_OK);
        return;
    }

    // Upgrade to SwapChain3 for frame indexing
    g_pswapChain = static_cast<IDXGISwapChain3*>(swapChain1);
    
    const UINT frameCount = 2;
    D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
    rtvHeapDesc.NumDescriptors = frameCount; // usually 2 or 3
    rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE; // RTVs are not shader visible

    if (FAILED(g_pd3dDevice->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&g_prtvHeap))))
    {
        MessageBoxA(nullptr, "Failed to Create Descriptor Heap", "Error", MB_OK);
        return;
    }

    for (UINT i = 0; i < frameCount; ++i) {
        ID3D12Resource* backBuffer;
        g_pswapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffer));

        D3D12_CPU_DESCRIPTOR_HANDLE handle = g_prtvHeap->GetCPUDescriptorHandleForHeapStart();
        handle.ptr += i * g_pd3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

        g_pd3dDevice->CreateRenderTargetView(backBuffer, nullptr, handle);
    }

    D3D12_VIEWPORT vp = {};
    vp.Width = static_cast<float>(width);
    vp.Height = static_cast<float>(height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    vp.TopLeftX = 0;
    vp.TopLeftY = 0;

    g_pcommandList->RSSetViewports(1, &vp);
}

void Graphics_DX12::Render(const Camera& camera) const
{
    const float clearColor[4] = {0.2f, 0.3f, 0.4f, 1.0f};
    const UINT rtvDescriptorSize = g_pd3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    const UINT frameIndex = g_pswapChain->GetCurrentBackBufferIndex();
    
    ID3D12Resource* backBuffer;
    g_pswapChain->GetBuffer(frameIndex, IID_PPV_ARGS(&backBuffer));
    
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle;
    rtvHandle.ptr = g_prtvHeap->GetCPUDescriptorHandleForHeapStart().ptr + frameIndex * rtvDescriptorSize;
    
    g_pcommandAllocator->Reset();
    g_pcommandList->Reset(g_pcommandAllocator, nullptr);

    // Transition to render target
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = backBuffer;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    g_pcommandList->ResourceBarrier(1, &barrier);
    
    // Set render target
    g_pcommandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);

    g_pcommandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);

    
    // Transition back to present
    std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
    g_pcommandList->ResourceBarrier(1, &barrier);

    g_pcommandList->Close();
    
    // Execute
    ID3D12CommandList* ppCommandLists[] = {g_pcommandList};
    g_pcommandQueue->ExecuteCommandLists(1, ppCommandLists);
    
    g_pswapChain->Present(1, 0);
}

void Graphics_DX12::CleanD3D() const
{
    if (g_pd3dDevice) g_pd3dDevice->Release();
    if (g_phardwareAdapter) g_phardwareAdapter->Release();
    if (g_pcommandQueue) g_pcommandQueue->Release();
    if (g_pcommandAllocator) g_pcommandAllocator->Release();
    if (g_pcommandList) g_pcommandList->Release();
    if (g_pdxgiFactory) g_pdxgiFactory->Release();
    if (g_pswapChain) g_pswapChain->Release();
    if (g_prtvHeap) g_prtvHeap->Release();
}
