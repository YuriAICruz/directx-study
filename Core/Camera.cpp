#include "Camera.h"

void Camera::UpdatePosition()
{
    position = DirectX::XMVectorSet(
        radius * cosf(pitch) * sinf(yaw),
        radius * sinf(pitch),
        radius * cosf(pitch) * cosf(yaw),
        0.0f
    );
    
    view = DirectX::XMMatrixLookAtLH(position, target, up);
    proj = DirectX::XMMatrixPerspectiveFovLH(DirectX::XM_PIDIV4, aspect, 0.1f, 100.0f);
}

void Camera::SetAspectRatio(int width, int height)
{
    aspect = static_cast<float>(width) / static_cast<float>(height);
}
