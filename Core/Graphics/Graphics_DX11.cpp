#include "Graphics_DX11.h"
#include "../Camera.h"

#include <assimp/scene.h>
#include <assimp/Importer.hpp>
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

Graphics_DX11::Graphics_DX11(HWND hWnd, int width, int height)
{
    DXGI_SWAP_CHAIN_DESC scd = {};
    scd.BufferCount = 1;
    scd.BufferDesc.Width = width;
    scd.BufferDesc.Height = height;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = hWnd;
    scd.SampleDesc.Count = 1;
    scd.Windowed = TRUE;

    if (FAILED(D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        nullptr, 0,
        D3D11_SDK_VERSION,
        &scd,
        &g_pSwapChain,
        &g_pd3dDevice,
        &g_featureLevel,
        &g_pImmediateContext)))
    {
        MessageBoxA(nullptr, "Failed to Create Device And Swap Chain", "Error", MB_OK);
        return;
    }

    ID3D11Texture2D* pBackBuffer = nullptr;
    g_pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pBackBuffer);
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_pRenderTargetView);
    pBackBuffer->Release();

    g_pImmediateContext->OMSetRenderTargets(1, &g_pRenderTargetView, nullptr);

    D3D11_VIEWPORT vp = {};
    vp.Width = static_cast<float>(width);
    vp.Height = static_cast<float>(height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    vp.TopLeftX = 0;
    vp.TopLeftY = 0;

    g_pImmediateContext->RSSetViewports(1, &vp);

    // Compile shaders
    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* errorBlob = nullptr;

    CompileShaderFromFile(L"Shaders/VertexShader.hlsl", "main", "vs_5_0", &vsBlob);
    CompileShaderFromFile(L"Shaders/PixelShader.hlsl", "main", "ps_5_0", &psBlob);

    // Create shaders
    g_pd3dDevice->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                                     &g_pVertexShader);
    g_pd3dDevice->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_pPixelShader);

    // Input layout
    D3D11_INPUT_ELEMENT_DESC layoutDesc[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex, u), D3D11_INPUT_PER_VERTEX_DATA, 0},
    };

    g_pd3dDevice->CreateInputLayout(layoutDesc, ARRAYSIZE(layoutDesc), vsBlob->GetBufferPointer(),
                                    vsBlob->GetBufferSize(),
                                    &g_pInputLayout);

    // Release shader blobs
    vsBlob->Release();
    psBlob->Release();

    if (!LoadMeshFromFBX("Models/Model.fbx", m_meshVertices, m_meshIndices))
    {
        MessageBoxA(nullptr, "Failed to load FBX mesh", "Error", MB_OK);
        return;
    }

    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = static_cast<UINT>(m_meshVertices.size() * sizeof(Vertex));
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = m_meshVertices.data();

    g_pd3dDevice->CreateBuffer(&bd, &initData, &g_pVertexBuffer);

    // Index buffer
    D3D11_BUFFER_DESC ibDesc = {};
    ibDesc.Usage = D3D11_USAGE_DEFAULT;
    ibDesc.ByteWidth = UINT(m_meshIndices.size() * sizeof(uint32_t));
    ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA ibData = {};
    ibData.pSysMem = m_meshIndices.data();

    g_pd3dDevice->CreateBuffer(&ibDesc, &ibData, &g_pIndexBuffer);

    // Save index count
    g_indexCount = static_cast<UINT>(m_meshIndices.size());

    if (!LoadCreateTexture("Textures/Model.png"))
    {
        MessageBoxA(nullptr, "Failed to load Texture", "Error", MB_OK);
        return;
    }
    CreateSampler();
    CreateConstantBuffer();
}

void Graphics_DX11::Render(const Camera& camera) const
{
    UpdateConstantBuffer(camera);
    
    float clearColor[4] = {0.2f, 0.3f, 0.4f, 1.0f}; // RGBA
    g_pImmediateContext->ClearRenderTargetView(g_pRenderTargetView, clearColor);

    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    g_pImmediateContext->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);
    g_pImmediateContext->IASetIndexBuffer(g_pIndexBuffer, DXGI_FORMAT_R32_UINT, 0);
    g_pImmediateContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g_pImmediateContext->IASetInputLayout(g_pInputLayout);

    g_pImmediateContext->PSSetShaderResources(0, 1, &g_pTextureRV);
    g_pImmediateContext->PSSetSamplers(0, 1, &g_pSamplerLinear);

    g_pImmediateContext->VSSetConstantBuffers(0, 1, &g_pConstantBuffer);

    g_pImmediateContext->VSSetShader(g_pVertexShader, nullptr, 0);
    g_pImmediateContext->PSSetShader(g_pPixelShader, nullptr, 0);

    g_pImmediateContext->DrawIndexed(g_indexCount, 0, 0);

    g_pSwapChain->Present(1, 0);
}

void Graphics_DX11::CleanD3D() const
{
    if (g_pRenderTargetView) g_pRenderTargetView->Release();
    if (g_pSwapChain) g_pSwapChain->Release();
    if (g_pImmediateContext) g_pImmediateContext->Release();
    if (g_pd3dDevice) g_pd3dDevice->Release();
    
    if (g_pTextureRV) g_pd3dDevice->Release();
    if (g_pSamplerLinear) g_pd3dDevice->Release();
    if (g_pConstantBuffer) g_pd3dDevice->Release();

    if (g_pVertexBuffer) g_pVertexBuffer->Release();
    if (g_pInputLayout) g_pInputLayout->Release();
    if (g_pVertexShader) g_pVertexShader->Release();
    if (g_pPixelShader) g_pPixelShader->Release();
}

HRESULT Graphics_DX11::CompileShaderFromFile(const wchar_t* filename, const char* entryPoint, const char* target,
                                             ID3DBlob** blob)
{
    ID3DBlob* errorBlob = nullptr;
    HRESULT hr = D3DCompileFromFile(
        filename, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        entryPoint, target, 0, 0, blob, &errorBlob
    );

    if (FAILED(hr))
    {
        if (errorBlob)
        {
            MessageBoxA(nullptr, (char*)errorBlob->GetBufferPointer(), "Shader Compile Error", MB_OK);
            errorBlob->Release();
        }
        else
        {
            MessageBoxA(nullptr, "Shader file not found or other error", "Error", MB_OK);
        }
    }

    return hr;
}

void Graphics_DX11::CreateSampler()
{
    D3D11_SAMPLER_DESC sampDesc = {};
    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampDesc.AddressU = sampDesc.AddressV = sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampDesc.MinLOD = 0;
    sampDesc.MaxLOD = D3D11_FLOAT32_MAX;

    g_pd3dDevice->CreateSamplerState(&sampDesc, &g_pSamplerLinear);
}

bool Graphics_DX11::LoadCreateTexture(const std::string& filePath)
{
    int width, height, channels;
    unsigned char* imageData = stbi_load(filePath.c_str(), &width, &height, &channels, 4);

    if (!imageData)
    {
        MessageBoxA(nullptr, "Failed to load image", "Error", MB_OK);
        return false;
    }

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = imageData;
    initData.SysMemPitch = width * 4;

    ID3D11Texture2D* texture = nullptr;
    HRESULT hr = g_pd3dDevice->CreateTexture2D(&desc, &initData, &texture);

    if (FAILED(hr))
    {
        MessageBoxA(nullptr, "Failed to create texture", "Error", MB_OK);
        stbi_image_free(imageData);
        return false;
    }

    g_pd3dDevice->CreateShaderResourceView(texture, nullptr, &g_pTextureRV);
    texture->Release();
    stbi_image_free(imageData);

    if (!g_pTextureRV)
    {
        MessageBoxA(nullptr, "Failed to load texture!", "Error", MB_OK);
        return false;
    }

    return true;
}

void Graphics_DX11::CreateConstantBuffer()
{
    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DEFAULT;
    cbd.ByteWidth = sizeof(ConstantBuffer);
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    g_pd3dDevice->CreateBuffer(&cbd, nullptr, &g_pConstantBuffer);
}

void Graphics_DX11::UpdateConstantBuffer(const Camera& camera) const
{
    ConstantBuffer cb = {};
    cb.worldViewProj = DirectX::XMMatrixTranspose(camera.world * camera.view * camera.proj);

    g_pImmediateContext->UpdateSubresource(g_pConstantBuffer, 0, nullptr, &cb, 0, 0);
}
