#pragma once

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#pragma comment (lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#include <iostream>

namespace DX11 
{
	class Renderer
	{
	public:
		struct Vertex {
			float x, y, z;
		};

		bool InitD3D(HWND& hWnd);
		void Render();
		void CleanD3D();
		std::vector<Vertex> LoadMeshFromFBX(const std::string& filePath);
		HRESULT CompileShaderFromFile(const wchar_t* filename, const char* entryPoint, const char* target, ID3DBlob** blob);
	private:
		D3D_FEATURE_LEVEL g_featureLevel;
		ID3D11Device* g_pd3dDevice = nullptr;
		ID3D11DeviceContext* g_pImmediateContext = nullptr;
		IDXGISwapChain* g_pSwapChain = nullptr;
		ID3D11RenderTargetView* g_pRenderTargetView = nullptr;

		ID3D11Buffer* g_pVertexBuffer = nullptr;
		ID3D11InputLayout* g_pInputLayout = nullptr;
		ID3D11VertexShader* g_pVertexShader = nullptr;
		ID3D11PixelShader* g_pPixelShader = nullptr;

		std::vector<Vertex> m_meshVertices;
	};
}

