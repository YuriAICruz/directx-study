#pragma once
#include <DirectXMath.h>

class Camera
{
public:
    DirectX::XMVECTOR position = DirectX::XMVectorZero();
    float radius = 5.0f;
    float yaw = 0.0f; // horizontal rotation (left/right)
    float pitch = 0.0f; // vertical rotation (up/down)
    
    float aspect = 1;
    
    DirectX::XMVECTOR target = DirectX::XMVectorZero();
    DirectX::XMVECTOR up = DirectX::XMVectorSet(0, 1, 0, 0);
    
    DirectX::XMMATRIX world = DirectX::XMMatrixIdentity();
    DirectX::XMMATRIX view = DirectX::XMMatrixIdentity();
    DirectX::XMMATRIX proj = DirectX::XMMatrixIdentity();
public:
    void UpdatePosition();
    void SetAspectRatio(int width, int height);

private:
    
};
