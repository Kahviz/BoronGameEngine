#include "MeshDX11.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

void MeshDX11::LoadMesh(const fs::path& p_file, MeshStruct& p_meshStruct) {
    Assimp::Importer imp{};
    const aiScene* scene = imp.ReadFile(
        p_file.string(),
        aiProcess_Triangulate |
        aiProcess_FlipUVs |
        aiProcess_GenNormals
    );

    if (!scene || !scene->HasMeshes()) {
        CreateError("Failed to load model: " + std::string(imp.GetErrorString()));
    }

    aiMesh* m = scene->mMeshes[0];
    if (!m || m->mNumVertices == 0) {
        CreateError("Invalid mesh data");
    }

    if (!m->HasNormals()) {
        CreateError("Mesh has no normals!");
    }

    //Vertices
    getVerticesMod().resize(m->mNumVertices);

    for (UINT i = 0; i < m->mNumVertices; ++i)
    {
        getVerticesMod()[i].brightness = 1.0f;

        getVerticesMod()[i].pos = {
            m->mVertices[i].x,
            m->mVertices[i].y,
            m->mVertices[i].z
        };

        getVerticesMod()[i].color = { 1, 1, 1 };

        getVerticesMod()[i].normal = {
            m->mNormals[i].x,
            m->mNormals[i].y,
            m->mNormals[i].z
        };

        if (m->HasTextureCoords(0)) {
            getVerticesMod()[i].uv = {
                m->mTextureCoords[0][i].x,
                m->mTextureCoords[0][i].y
            };
        }
        else {
            getVerticesMod()[i].uv = { 0.0f, 0.0f };
        }
    }

    getIndicesMod().clear();
    getIndicesMod().reserve(m->mNumFaces * 3);

    for (UINT i = 0; i < m->mNumFaces; ++i) {
        const aiFace& face = m->mFaces[i];

        if (face.mNumIndices != 3) {
            continue;
        }

        getIndicesMod().push_back(face.mIndices[0]);
        getIndicesMod().push_back(face.mIndices[1]);
        getIndicesMod().push_back(face.mIndices[2]);
    }

    m_indexCount = static_cast<UINT>(getIndicesMod().size());

    if (m_indexCount == 0) {
        CreateError("Mesh has no indices");
    }

    D3D11_BUFFER_DESC vbd{};
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vbd.ByteWidth = sizeof(Vertex) * static_cast<UINT>(getVertices().size());
    vbd.Usage = D3D11_USAGE_DEFAULT;

    D3D11_SUBRESOURCE_DATA vsd{};
    vsd.pSysMem = getVerticesMod().data();

    if (FAILED(p_meshStruct.device.dx11Device.Get()->CreateBuffer(&vbd, &vsd, &m_vb))) {
        CreateError("Failed to create Vertex buffer");
    }

    D3D11_BUFFER_DESC ibd{};
    ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    ibd.ByteWidth = sizeof(uint32_t) * m_indexCount;
    ibd.Usage = D3D11_USAGE_DEFAULT;

    D3D11_SUBRESOURCE_DATA isd{};
    isd.pSysMem = getIndicesMod().data();

    if (FAILED(p_meshStruct.device.dx11Device->CreateBuffer(&ibd, &isd, &m_ib))) {
        CreateError("Failed to create index buffer");
    }
}

void MeshDX11::Draw(MeshDrawStruct& p_meshDrawStruct) const {
    static D3D_PRIMITIVE_TOPOLOGY lastTopology{};
    D3D_PRIMITIVE_TOPOLOGY currentTopology = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

    UINT stride = sizeof(Vertex);
    UINT offset = 0;

    p_meshDrawStruct.dx11.ctx->IASetVertexBuffers(0, 1, &m_vb, &stride, &offset);
    p_meshDrawStruct.dx11.ctx->IASetIndexBuffer(m_ib, DXGI_FORMAT_R32_UINT, 0);

    if (lastTopology != currentTopology) {
        p_meshDrawStruct.dx11.ctx->IASetPrimitiveTopology(currentTopology);
        lastTopology = currentTopology; 
    }

    p_meshDrawStruct.dx11.ctx->DrawIndexed(m_indexCount, 0, 0);
}