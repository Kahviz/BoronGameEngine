#include "Mesh.h"

#include <mutex>
#include <unordered_set>

#ifdef BGE_WIN
#include "DX11/MeshDX11.h"
#endif

#include "Vulkan/MeshVulkan.h"

#include "GraphicsAPI.h"
std::shared_ptr<Mesh> Mesh::Load(const fs::path& p_file, MeshStruct& p_meshStruct) { //This function is ai wrotten I will rewrite it myself [MOD]
    static std::mutex CacheMutex;
    static std::unordered_map<fs::path, std::shared_ptr<Mesh>> Cache;
    static std::unordered_set<fs::path> Loading;

    const fs::path path = p_file.lexically_normal();

    std::unique_lock<std::mutex> lock(CacheMutex);

    if (const auto it = Cache.find(path); it != Cache.end()) {
        return it->second;
    }

    if (Loading.contains(path)) {
        CreateError("Reentrant mesh load detected: " + path.string());
    }

    Loading.insert(path);

    struct LoadingGuard {
        std::mutex& mtx;
        std::unordered_set<fs::path>& set;
        const fs::path& key;
        bool active = true;

        ~LoadingGuard() {
            if (active) {
                std::lock_guard<std::mutex> g(mtx);
                set.erase(key);
            }
        }
    } guard{ CacheMutex, Loading, path };

    lock.unlock();

    std::shared_ptr<Mesh> mesh;
    const GraphicsAPIType apiType = GraphicsAPI::getGraphicsAPIType();

    #ifdef BGE_WIN
        if (apiType == GraphicsAPIType::DirectX11) {
            mesh = std::make_shared<MeshDX11>();
        }
    #endif

    #ifdef BGE_VULKAN
        if (apiType == GraphicsAPIType::Vulkan) {
            mesh = std::make_shared<MeshVulkan>();
        }
    #endif

    if (!mesh) {
        CreateError("Unsupported graphics API while loading a mesh: " + path.string());
        throw std::runtime_error("Unsupported graphics API: " + path.string());
    }

    mesh->LoadMesh(p_file, p_meshStruct);
    mesh->getMeshPath() = p_file;
    mesh->getMeshFileName() = p_file.filename().string();

    lock.lock();
    Cache.emplace(path, mesh);
    Loading.erase(path);
    guard.active = false;

    return mesh;
}