#include "IDevice.h"
#include "../framework.h"

#include <assimp/scene.h>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <iostream>


void IDevice::Render(const Camera& camera) const
{
    MessageBoxA(nullptr, "Not Implemented", "Error", MB_OK);
}

void IDevice::CleanD3D() const
{
    MessageBoxA(nullptr, "Not Implemented", "Error", MB_OK);
}

bool IDevice::LoadMeshFromFBX(const std::string& filePath, std::vector<Vertex>& vertices,
                              std::vector<uint32_t>& indices)
{
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(filePath,
                                             aiProcess_Triangulate |
                                             aiProcess_JoinIdenticalVertices |
                                             aiProcess_ConvertToLeftHanded |
                                             aiProcess_GenNormals);

    if (!scene || !scene->HasMeshes())
    {
        MessageBoxA(nullptr, importer.GetErrorString(), "Assimp Error", MB_OK);
        return false;
    }

    aiMesh* mesh = scene->mMeshes[0]; // load only first mesh

    vertices.clear();
    for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
    {
        aiVector3D pos = mesh->mVertices[i];

        aiVector3D uv = mesh->HasTextureCoords(0) ? mesh->mTextureCoords[0][i] : aiVector3D(0, 0, 0);

        vertices.push_back({pos.x, pos.y, pos.z, uv.x, uv.y});
    }

    indices.clear();
    for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
    {
        aiFace& face = mesh->mFaces[i];
        if (face.mNumIndices != 3) continue; // ensure it's a triangle

        indices.push_back(face.mIndices[0]);
        indices.push_back(face.mIndices[1]);
        indices.push_back(face.mIndices[2]);
    }

    return true;
}

bool IDevice::LoadCreateTexture(const std::string& filePath)
{
    MessageBoxA(nullptr, "Not Implemented", "Error", MB_OK);
    return false;
}

void IDevice::CreateConstantBuffer()
{
    MessageBoxA(nullptr, "Not Implemented", "Error", MB_OK);
}

void IDevice::UpdateConstantBuffer(const Camera& camera) const
{
    MessageBoxA(nullptr, "Not Implemented", "Error", MB_OK);
}

void IDevice::CreateSampler()
{
    MessageBoxA(nullptr, "Not Implemented", "Error", MB_OK);
}
