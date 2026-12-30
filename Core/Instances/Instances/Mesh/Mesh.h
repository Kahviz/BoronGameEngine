#pragma once

#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <stdexcept>

#include "BoronMathLibrary.h"
#include "Instances/Vertex.h"

#include "Logger/Logger.h"

#include "BoronPlatform.h"

#ifdef BGE_WIN 
#include <d3d11.h>
#endif

#ifdef BGE_VULKAN
#include <vulkan/vulkan.h>
#endif

#include "GraphicsTypes.h"

struct MeshDrawStruct {
    union {
        #ifdef BGE_VULKAN
        struct {
            VkCommandBuffer commandBuffer{};
        } vulkan;
        #endif

        #ifdef BGE_WIN
        struct {
            ID3D11DeviceContext* ctx{};
        } dx11;
        #endif
    };
};

struct MeshStruct {
#ifdef BGE_VULKAN
    VkPhysicalDevice physicalDevice{};
    VkCommandPool commandPool{};
    VkQueue graphicsQueue{};

    GraphicsDevice device{};
#endif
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