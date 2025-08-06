#pragma once
#include <string>
#include <vector>

#include "Matrix.h"

class Camera;

class IDevice
{
public:
    struct Vertex
    {
        float x, y, z;
        float u, v;
    };
    
    virtual void Render(const Camera& camera) const;
    virtual void CleanD3D() const;

protected:
    static bool LoadMeshFromFBX(const std::string& filePath, std::vector<Vertex>& vertices, std::vector<uint32_t>& indices);
    virtual bool LoadCreateTexture(const std::string& filePath);
    virtual void CreateConstantBuffer();
    virtual void UpdateConstantBuffer(const Camera& camera) const;
    virtual void CreateSampler();
};
