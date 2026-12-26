#pragma once

#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <stdexcept>

#include "GLOBALS.h"

#include "BoronMathLibrary.h"
#include "Instances/Vertex.h"

#include "Logger/Logger.h"

#include "BoronPlatform.h"

#ifdef BGE_WIN 
#include <d3d11.h>
#endif
#include <vulkan/vulkan.h>

#include "GraphicsDevice.h"

struct MeshDrawStruct {
    union {
        struct {
            VkCommandBuffer commandBuffer{};
        } vulkan;

        struct {
            #ifdef BGE_WIN
                ID3D11DeviceContext* ctx{};
            #endif
        } dx11;
    };
};

struct MeshStruct {
    VkPhysicalDevice physicalDevice{};
    VkCommandPool commandPool{};
    VkQueue graphicsQueue{};

    GraphicsDevice device{};
};

class Mesh
{
public:
    virtual void LoadMesh(const fs::path& p_file, MeshStruct& p_meshStruct) = 0;
    virtual void Draw(MeshDrawStruct& p_meshDrawStruct) const = 0;

    static std::shared_ptr<Mesh> Load(const fs::path& p_file, MeshStruct& p_meshStruct);

    std::string& getMeshFileName() {
        return m_meshFileName;
    }

    fs::path& getMeshPath() {
        return m_meshPath;
    }

    bool& getIsCached() {
        return m_cached;
    }

    const std::vector<uint32_t>& getIndices() const {
        return m_indices;
    }

    const std::vector<Vertex>& getVertices() const {
        return m_verts;
    }

    std::vector<uint32_t>& getIndicesMod() {
        return m_indices;
    }

    std::vector<Vertex>& getVerticesMod() {
        return m_verts;
    }
private:
    fs::path m_meshPath;
    std::string m_meshFileName;
    bool m_cached = false;

    std::vector<Vertex> m_verts{};
    std::vector<uint32_t> m_indices{};
};