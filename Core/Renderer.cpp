#include "Renderer.h"

#include "Graphics/Graphics_DX11.h"
#include "Graphics/Graphics_DX12.h"

namespace Rendering
{
    Renderer::~Renderer()
    {
        if(g_pDevice!=nullptr) delete(g_pDevice);
    }

    bool Renderer::InitD3D(HWND& hWnd, GRAPHICS_API api, int width, int height)
    {
        switch (api)
        {
        case DX11:
            g_pDevice = new Graphics_DX11(hWnd, width, height);
            break;
        case DX12:
            g_pDevice = new Graphics_DX12(hWnd, width, height);
            break;
        default:
            MessageBoxA(nullptr, "Invalid Graphics API", "Error", MB_OK);
            return false;
        }

        return true;
    }

    void Renderer::Render(const Camera& camera) const
    {
        g_pDevice->Render(camera);
    }

    void Renderer::CleanD3D() const
    {
        g_pDevice->CleanD3D();
    }
}
