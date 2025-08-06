#pragma once
#include "Graphics_DX11.h"
#include "IDevice.h"

class Graphics_DX12 : public IDevice
{
public:
    Graphics_DX12(HWND hWnd, int width, int height);
};
