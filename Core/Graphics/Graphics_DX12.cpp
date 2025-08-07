#include "Graphics_DX12.h"

#include "../Camera.h"
#include <d3d12.h>
#include <d3dcompiler.h>
#include <dxgi.h>
#include <wrl.h>
#include <comdef.h>

Graphics_DX12::Graphics_DX12(HWND hWnd, int width, int height)
{
    if (!CreateDevice()) return;

    if (!CreateFence()) return;

    if (!CreateCommands()) return;

    if (!CreateSwapChain(hWnd, width, height)) return;

    const UINT frameCount = 2;
    if (!CreateDescriptorHeaps(frameCount)) return;

    if (!CreateRootSignature()) return;

    if (!CreatePipelineState()) return;
    
    g_viewport = {};
    g_viewport.Width = static_cast<float>(width);
    g_viewport.Height = static_cast<float>(height);
    g_viewport.MinDepth = 0.0f;
    g_viewport.MaxDepth = 1.0f;
    g_viewport.TopLeftX = 0;
    g_viewport.TopLeftY = 0;

    if (!CreateConstantBuffers()) return;
    
    if (!CreateVertexIndexBuffers()) return;
}

void Graphics_DX12::Render(const Camera& camera) const
{
    UpdateConstantBuffer(camera);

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

    D3D12_RECT scissor = {0, 0, static_cast<LONG>(g_viewport.Width), static_cast<LONG>(g_viewport.Height)};
    g_pcommandList->RSSetViewports(1, &g_viewport);
    g_pcommandList->RSSetScissorRects(1, &scissor);

    g_pcommandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);

    g_pcommandList->SetGraphicsRootSignature(g_prootSignature);

    ID3D12DescriptorHeap* heaps[] = {g_pcbvHeap, g_samplerHeap};
    g_pcommandList->SetDescriptorHeaps(_countof(heaps), heaps);
    g_pcommandList->SetGraphicsRootDescriptorTable(0, g_pcbvHeap->GetGPUDescriptorHandleForHeapStart());

    g_pcommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g_pcommandList->IASetVertexBuffers(0, 1, &g_vertexBufferView);
    g_pcommandList->IASetIndexBuffer(&g_indexBufferView);

    g_pcommandList->SetGraphicsRootConstantBufferView(1, g_pConstantBuffer->GetGPUVirtualAddress());

    const UINT indexCount = static_cast<UINT>(m_meshIndices.size());
    g_pcommandList->DrawIndexedInstanced(indexCount, 1, 0, 0, 0);

    // Transition back to present
    std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
    g_pcommandList->ResourceBarrier(1, &barrier);

    g_pcommandList->Close();

    // Execute
    ID3D12CommandList* ppCommandLists[] = {g_pcommandList};
    g_pcommandQueue->ExecuteCommandLists(1, ppCommandLists);

    g_pswapChain->Present(1, 0);

    g_pcommandQueue->Signal(g_pfence, ++g_fenceValue);

    // Wait until the GPU has completed execution
    if (g_pfence->GetCompletedValue() < g_fenceValue)
    {
        g_pfence->SetEventOnCompletion(g_fenceValue, g_fenceEvent);
        WaitForSingleObject(g_fenceEvent, INFINITE);
    }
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
    if (g_prootSignature) g_prootSignature->Release();
    if (g_ppipelineState) g_ppipelineState->Release();
    if (g_pvertexBuffer) g_pvertexBuffer->Release();
    if (g_pvertexBufferUpload) g_pvertexBufferUpload->Release();
    if (g_pindexBuffer) g_pindexBuffer->Release();
    if (g_pindexBufferUpload) g_pindexBufferUpload->Release();
}


bool Graphics_DX12::CompileShaders(ID3DBlob** vertexShaderBlob, ID3DBlob** pixelShaderBlob)
{
    ID3DBlob* errorBlob = nullptr;
    if (FAILED(D3DCompileFromFile(L"Shaders/VertexShader.hlsl", nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "main", "vs_5_0", 0, 0, vertexShaderBlob, &errorBlob)))
    {
        if (errorBlob)
        {
            MessageBoxA(nullptr, static_cast<char*>(errorBlob->GetBufferPointer()), "Error", MB_OK);
            errorBlob->Release();
        }
        else
        {
            MessageBoxA(nullptr, "Failed to decompile VertexShader.hlsl", "Error", MB_OK);
        }
        return false;
    }

    if (FAILED(D3DCompileFromFile(L"Shaders/PixelShader.hlsl", nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "main", "ps_5_0", 0, 0, pixelShaderBlob, &errorBlob)))
    {
        if (errorBlob)
        {
            MessageBoxA(nullptr, static_cast<char*>(errorBlob->GetBufferPointer()), "Error", MB_OK);
            errorBlob->Release();
        }
        else
        {
            MessageBoxA(nullptr, "Failed to decompile VertexShader.hlsl", "Error", MB_OK);
        }
        return false;
    }

    return true;
}

void Graphics_DX12::UpdateConstantBuffer(const Camera& camera) const
{
    const D3D12_RANGE readRange = {0, 0};
    ConstantBufferData cbData = {};

    cbData.modelViewProj = DirectX::XMMatrixTranspose(camera.world * camera.view * camera.proj);
    memcpy(g_pConstantBufferDataBegin, &cbData, sizeof(cbData));
    g_pConstantBuffer->Unmap(0, nullptr);
}


bool Graphics_DX12::CreateDevice()
{
    ID3D12Debug* debugController;

    if (FAILED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
    {
        MessageBoxA(nullptr, "Failed to Get Debug Interface", "Error", MB_OK);
    }
    debugController->EnableDebugLayer();

    if (FAILED(D3D12CreateDevice(
        nullptr,
        D3D_FEATURE_LEVEL_11_0,
        IID_PPV_ARGS(&g_pd3dDevice)
    )))
    {
        MessageBoxA(nullptr, "Failed to Create Device", "Error", MB_OK);
        return false;
    }
    return true;
}

bool Graphics_DX12::CreateFence()
{
    if (FAILED(g_pd3dDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_pfence))))
    {
        MessageBoxA(nullptr, "Failed to Create Fence", "Error", MB_OK);
        return false;
    }
    g_fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    return true;
}

bool Graphics_DX12::CreateCommands()
{
    D3D12_COMMAND_QUEUE_DESC queueDesc = {};
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

    if (FAILED(g_pd3dDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&g_pcommandQueue))))
    {
        MessageBoxA(nullptr, "Failed to Create Command Queue", "Error", MB_OK);
        return false;
    }

    if (FAILED(g_pd3dDevice->CreateCommandAllocator(
        D3D12_COMMAND_LIST_TYPE_DIRECT,
        IID_PPV_ARGS(&g_pcommandAllocator)
    )))
    {
        MessageBoxA(nullptr, "Failed to Create Command Allocator", "Error", MB_OK);
        return false;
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
        return false;
    }
    return true;
}

bool Graphics_DX12::CreateSwapChain(HWND hWnd, int width, int height)
{
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&g_pdxgiFactory))))
    {
        MessageBoxA(nullptr, "Failed to Create DXGI Factory", "Error", MB_OK);
        return false;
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
        return false;
    }

    // Upgrade to SwapChain3 for frame indexing
    g_pswapChain = static_cast<IDXGISwapChain3*>(swapChain1);
    return true;
}

bool Graphics_DX12::CreateDescriptorHeaps(const UINT& frameCount)
{
    D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
    rtvHeapDesc.NumDescriptors = frameCount; // usually 2 or 3
    rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    if (FAILED(g_pd3dDevice->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&g_prtvHeap))))
    {
        MessageBoxA(nullptr, "Failed to Create RTV Descriptor Heap", "Error", MB_OK);
        return false;
    }

    for (UINT i = 0; i < frameCount; ++i)
    {
        ID3D12Resource* backBuffer;
        g_pswapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffer));

        D3D12_CPU_DESCRIPTOR_HANDLE handle = g_prtvHeap->GetCPUDescriptorHandleForHeapStart();
        handle.ptr += i * g_pd3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

        g_pd3dDevice->CreateRenderTargetView(backBuffer, nullptr, handle);
    }

    //m_rtvDescriptorSize = g_pd3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    D3D12_DESCRIPTOR_HEAP_DESC cbvHeapDesc = {};
    cbvHeapDesc.NumDescriptors = 2; // CBV + SRV
    cbvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    cbvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE; // Important for binding in shaders
    if (FAILED(g_pd3dDevice->CreateDescriptorHeap(&cbvHeapDesc, IID_PPV_ARGS(&g_pcbvHeap))))
    {
        MessageBoxA(nullptr, "Failed to Create CBV Heap", "Error", MB_OK);
        return false;
    }

    //m_cbvSrvDescriptorSize = g_pd3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    return true;
}

bool Graphics_DX12::CreateRootSignature()
{
    // Descriptor range for SRV (t0)
    D3D12_DESCRIPTOR_RANGE srvRange = {};
    srvRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    srvRange.NumDescriptors = 1;
    srvRange.BaseShaderRegister = 0; // t0
    srvRange.RegisterSpace = 0;
    srvRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    // Descriptor range for Sampler (s0)
    D3D12_DESCRIPTOR_RANGE samplerRange = {};
    samplerRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
    samplerRange.NumDescriptors = 1;
    samplerRange.BaseShaderRegister = 0; // s0
    samplerRange.RegisterSpace = 0;
    samplerRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    D3D12_ROOT_PARAMETER rootParameters[3] = {};

    // Constant Buffer at b0
    rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameters[0].Descriptor.ShaderRegister = 0;
    rootParameters[0].Descriptor.RegisterSpace = 0;
    rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;

    // Descriptor table for SRV (texture)
    rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[1].DescriptorTable.NumDescriptorRanges = 1;
    rootParameters[1].DescriptorTable.pDescriptorRanges = &srvRange;
    rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    // Descriptor table for Sampler
    rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[2].DescriptorTable.NumDescriptorRanges = 1;
    rootParameters[2].DescriptorTable.pDescriptorRanges = &samplerRange;
    rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.NumParameters = _countof(rootParameters);
    rootSignatureDesc.pParameters = rootParameters;
    rootSignatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    ID3DBlob* signatureBlob = nullptr;
    ID3DBlob* errorBlob = nullptr;
    if (FAILED(
        D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob)))
    {
        if (errorBlob)
        {
            MessageBoxA(nullptr, static_cast<char*>(errorBlob->GetBufferPointer()), "Error", MB_OK);
            errorBlob->Release();
        }
        else
        {
            MessageBoxA(nullptr, "Failed to Create D3D12 Serialize Root Signature", "Error", MB_OK);
        }

        signatureBlob->Release();
        return false;
    }

    if (FAILED(
        g_pd3dDevice->CreateRootSignature(0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(),
            IID_PPV_ARGS(&g_prootSignature))))
    {
        MessageBoxA(nullptr, "Failed to Create Root Signature", "Error", MB_OK);

        signatureBlob->Release();
        return false;
    }
    signatureBlob->Release();
    return true;
}

bool Graphics_DX12::CreatePipelineState()
{
    static_assert(sizeof(Vertex) == 20, "Vertex size unexpected!");
    D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {
            "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex, u), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
            0
        },
    };

    D3D12_RASTERIZER_DESC rasterizerDesc = {};
    rasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;
    rasterizerDesc.CullMode = D3D12_CULL_MODE_BACK;
    rasterizerDesc.FrontCounterClockwise = FALSE;
    rasterizerDesc.DepthClipEnable = TRUE;

    D3D12_BLEND_DESC blendDesc = {};
    blendDesc.AlphaToCoverageEnable = FALSE;
    blendDesc.IndependentBlendEnable = FALSE;
    blendDesc.RenderTarget[0].BlendEnable = FALSE;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

    D3D12_DEPTH_STENCIL_DESC depthStencilDesc = {};
    depthStencilDesc.DepthEnable = FALSE;
    depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
    depthStencilDesc.StencilEnable = FALSE;
    depthStencilDesc.StencilReadMask = D3D12_DEFAULT_STENCIL_READ_MASK;
    depthStencilDesc.StencilWriteMask = D3D12_DEFAULT_STENCIL_WRITE_MASK;
    depthStencilDesc.FrontFace.StencilFailOp = D3D12_STENCIL_OP_KEEP;
    depthStencilDesc.FrontFace.StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
    depthStencilDesc.FrontFace.StencilPassOp = D3D12_STENCIL_OP_KEEP;
    depthStencilDesc.FrontFace.StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    depthStencilDesc.BackFace = depthStencilDesc.FrontFace;

    ID3DBlob* vertexShaderBlob = nullptr;
    ID3DBlob* pixelShaderBlob = nullptr;

    if (!CompileShaders(&vertexShaderBlob, &pixelShaderBlob)) return false;
    
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.InputLayout = {inputLayout, _countof(inputLayout)};
    psoDesc.pRootSignature = g_prootSignature;
    psoDesc.VS = {vertexShaderBlob->GetBufferPointer(), vertexShaderBlob->GetBufferSize()};
    psoDesc.PS = {pixelShaderBlob->GetBufferPointer(), pixelShaderBlob->GetBufferSize()};
    psoDesc.RasterizerState = rasterizerDesc;
    psoDesc.BlendState = blendDesc;
    psoDesc.DepthStencilState = depthStencilDesc;
    psoDesc.SampleMask = UINT_MAX;
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.NumRenderTargets = 1;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.SampleDesc.Count = 1;
    psoDesc.DSVFormat = DXGI_FORMAT_UNKNOWN;
    psoDesc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;

    if (FAILED(g_pd3dDevice->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&g_ppipelineState))))
    {
        MessageBoxA(nullptr, "Failed to Create Graphics Pipeline State", "Error", MB_OK);
        return false;
    }

    vertexShaderBlob->Release();
    pixelShaderBlob->Release();
    return true;
}

bool Graphics_DX12::CreateConstantBuffers()
{
    D3D12_HEAP_PROPERTIES heapPropsUpload = {};
    heapPropsUpload.Type = D3D12_HEAP_TYPE_UPLOAD;
    heapPropsUpload.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
    heapPropsUpload.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
    heapPropsUpload.CreationNodeMask = 1;
    heapPropsUpload.VisibleNodeMask = 1;

    D3D12_RESOURCE_DESC constantBufferDesc = {};
    constantBufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    constantBufferDesc.Width = (sizeof(ConstantBufferData) + 255) & ~255; // Align to 256 bytes
    constantBufferDesc.Height = 1;
    constantBufferDesc.DepthOrArraySize = 1;
    constantBufferDesc.MipLevels = 1;
    constantBufferDesc.SampleDesc.Count = 1;
    constantBufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    
    if (FAILED(g_pd3dDevice->CreateCommittedResource(
        &heapPropsUpload,
        D3D12_HEAP_FLAG_NONE,
        &constantBufferDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&g_pConstantBuffer))))
    {
        MessageBoxA(nullptr, "Failed to Create Committed Constant Buffer Resource", "Error", MB_OK);
        return false;
    }
    
    const D3D12_RANGE readRange = {0, 0};

    ConstantBufferData cbData = {};
    cbData.modelViewProj = DirectX::XMMatrixTranspose(DirectX::XMMatrixIdentity());
    g_pConstantBuffer->Map(0, &readRange, reinterpret_cast<void**>(&g_pConstantBufferDataBegin));
    memcpy(g_pConstantBufferDataBegin, &cbData, sizeof(cbData));
    g_pConstantBuffer->Unmap(0, nullptr);

    D3D12_CONSTANT_BUFFER_VIEW_DESC constantBufferViewDesc = {};
    constantBufferViewDesc.BufferLocation = g_pConstantBuffer->GetGPUVirtualAddress();
    constantBufferViewDesc.SizeInBytes = (sizeof(ConstantBufferData) + 255) & ~255;
    g_pd3dDevice->CreateConstantBufferView(&constantBufferViewDesc, g_pcbvHeap->GetCPUDescriptorHandleForHeapStart());
    D3D12_GPU_DESCRIPTOR_HANDLE handle = g_pcbvHeap->GetGPUDescriptorHandleForHeapStart();
    assert(handle.ptr != 0);
    
    return true;
}

bool Graphics_DX12::CreateVertexIndexBuffers()
{
    if (!LoadMeshFromFBX("Models/Model.fbx", m_meshVertices, m_meshIndices))
    {
        MessageBoxA(nullptr, "Failed to load FBX mesh", "Error", MB_OK);
        return false;
    }

    const UINT vertexBufferSize = static_cast<UINT>(m_meshVertices.size() * sizeof(Vertex));

    D3D12_HEAP_PROPERTIES heapPropsDefault = {};
    heapPropsDefault.Type = D3D12_HEAP_TYPE_DEFAULT;
    heapPropsDefault.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
    heapPropsDefault.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
    heapPropsDefault.CreationNodeMask = 1;
    heapPropsDefault.VisibleNodeMask = 1;

    D3D12_HEAP_PROPERTIES heapPropsUpload = {};
    heapPropsUpload.Type = D3D12_HEAP_TYPE_UPLOAD;
    heapPropsUpload.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
    heapPropsUpload.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
    heapPropsUpload.CreationNodeMask = 1;
    heapPropsUpload.VisibleNodeMask = 1;

    D3D12_RESOURCE_DESC vertexBufferDesc = {};
    vertexBufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    vertexBufferDesc.Alignment = 0;
    vertexBufferDesc.Width = vertexBufferSize; // size in bytes
    vertexBufferDesc.Height = 1;
    vertexBufferDesc.DepthOrArraySize = 1;
    vertexBufferDesc.MipLevels = 1;
    vertexBufferDesc.Format = DXGI_FORMAT_UNKNOWN;
    vertexBufferDesc.SampleDesc.Count = 1;
    vertexBufferDesc.SampleDesc.Quality = 0;
    vertexBufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    vertexBufferDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

    if (FAILED(g_pd3dDevice->CreateCommittedResource(
        &heapPropsDefault,
        D3D12_HEAP_FLAG_NONE,
        &vertexBufferDesc,
        D3D12_RESOURCE_STATE_COPY_DEST,
        nullptr,
        IID_PPV_ARGS(&g_pvertexBuffer))))
    {
        MessageBoxA(nullptr, "Failed to Create Committed Vertex Resource", "Error", MB_OK);
        return false;
    }

    if (FAILED(g_pd3dDevice->CreateCommittedResource(
        &heapPropsUpload,
        D3D12_HEAP_FLAG_NONE,
        &vertexBufferDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&g_pvertexBufferUpload)
    )))
    {
        MessageBoxA(nullptr, "Failed to Create Committed Vertex Upload Resource", "Error", MB_OK);
        return false;
    }

    const UINT indexBufferSize = static_cast<UINT>(m_meshIndices.size() * sizeof(uint32_t));
    D3D12_RESOURCE_DESC indexBufferDesc = vertexBufferDesc;
    indexBufferDesc.Width = indexBufferSize;

    if (FAILED(g_pd3dDevice->CreateCommittedResource(
        &heapPropsDefault,
        D3D12_HEAP_FLAG_NONE,
        &indexBufferDesc,
        D3D12_RESOURCE_STATE_COPY_DEST,
        nullptr,
        IID_PPV_ARGS(&g_pindexBuffer))))
    {
        MessageBoxA(nullptr, "Failed to Create Committed Index Upload Resource", "Error", MB_OK);
        return false;
    }

    // Create upload heap resource
    if (FAILED(g_pd3dDevice->CreateCommittedResource(
        &heapPropsUpload,
        D3D12_HEAP_FLAG_NONE,
        &indexBufferDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&g_pindexBufferUpload)
    )))
    {
        MessageBoxA(nullptr, "Failed to Create Committed Index Upload Resource", "Error", MB_OK);
        return false;
    }

    // Copy data to upload heap
    const D3D12_RANGE readRange = {0, 0};

    UINT8* pVertexDataBegin;
    g_pvertexBufferUpload->Map(0, &readRange, reinterpret_cast<void**>(&pVertexDataBegin));
    memcpy(pVertexDataBegin, m_meshVertices.data(), vertexBufferSize);
    g_pvertexBufferUpload->Unmap(0, nullptr);

    UINT8* pIndexDataBegin;
    g_pindexBufferUpload->Map(0, &readRange, reinterpret_cast<void**>(&pIndexDataBegin));
    memcpy(pIndexDataBegin, m_meshIndices.data(), indexBufferSize);
    g_pindexBufferUpload->Unmap(0, nullptr);

    if (g_pcommandList->GetType() == D3D12_COMMAND_LIST_TYPE_DIRECT)
    {
        g_pcommandList->Close();
    }

    g_pcommandAllocator->Reset();
    g_pcommandList->Reset(g_pcommandAllocator, nullptr);

    // --- Copy from upload heap to default heap ---
    g_pcommandList->CopyBufferRegion(g_pvertexBuffer, 0, g_pvertexBufferUpload, 0, vertexBufferSize);
    g_pcommandList->CopyBufferRegion(g_pindexBuffer, 0, g_pindexBufferUpload, 0, indexBufferSize);

    // --- Transition vertex buffer to VERTEX_AND_CONSTANT_BUFFER ---
    D3D12_RESOURCE_BARRIER vertexBarrier = {};
    vertexBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    vertexBarrier.Transition.pResource = g_pvertexBuffer;
    vertexBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    vertexBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
    vertexBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

    // --- Transition index buffer to INDEX_BUFFER ---
    D3D12_RESOURCE_BARRIER indexBarrier = {};
    indexBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    indexBarrier.Transition.pResource = g_pindexBuffer;
    indexBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    indexBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_INDEX_BUFFER;
    indexBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

    g_pcommandList->ResourceBarrier(1, &vertexBarrier);
    g_pcommandList->ResourceBarrier(1, &indexBarrier);

    const UINT vertexStrideBytes = sizeof(Vertex);
    g_vertexBufferView = {};
    g_vertexBufferView.BufferLocation = g_pvertexBuffer->GetGPUVirtualAddress();
    g_vertexBufferView.SizeInBytes = vertexBufferSize;
    g_vertexBufferView.StrideInBytes = vertexStrideBytes;

    g_indexBufferView = {};
    g_indexBufferView.BufferLocation = g_pindexBuffer->GetGPUVirtualAddress();
    g_indexBufferView.Format = DXGI_FORMAT_R32_UINT; // or R16_UINT if using 16-bit indices
    g_indexBufferView.SizeInBytes = indexBufferSize;

    g_pcommandList->Close();

    ID3D12CommandList* ppCommandLists[] = {g_pcommandList};
    g_pcommandQueue->ExecuteCommandLists(1, ppCommandLists);
    g_pcommandQueue->Signal(g_pfence, g_fenceValue);

    if (g_pfence->GetCompletedValue() < g_fenceValue)
    {
        g_pfence->SetEventOnCompletion(g_fenceValue, g_fenceEvent);
        if (WaitForSingleObject(g_fenceEvent, INFINITE))
        {
            MessageBoxA(nullptr, "Failed to wait for fence", "Error", MB_OK);
            return false;
        }
    }
    return true;
}