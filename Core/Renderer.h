#pragma once

#include "framework.h"
#include "Graphics/IDevice.h"

class IBlob;
class Camera;
class IResourceView;

namespace Rendering
{
    class Renderer
    {
    public:
        ~Renderer();
        enum GRAPHICS_API
        {
            DX11 = 0,
            DX12 = 1
        };

        bool InitD3D(HWND& hWnd, GRAPHICS_API api, int width, int height);
        void Render(const Camera& camera) const;
        void CleanD3D() const;

    private:
        IDevice* g_pDevice;
    };
}
