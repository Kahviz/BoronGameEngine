#include "SaveProject.h"

#include <fstream>
#include <filesystem>
#include <iostream>

#include "GLOBALS.h"
#include "Components.h"
#include "Texture.h"

#include "IRenderer.h"

#include "BoronPlatform.h"

#ifdef BGE_WIN 
#include "Dx11Renderer.h"
#endif

#ifdef BGE_VULKAN
#include "VulkanRender.h"
#endif

#include "GraphicsAPI.h"

namespace fs = std::filesystem;

void SaveProject::Save(ECS& p_ecs) {
    fs::path path = savings / g_projectName;
    fs::path meshFilesPath = savings / g_projectName / "MeshFiles";

    fs::create_directories(meshFilesPath);

    std::ofstream file(path / "save.bge");

    std::unordered_map<fs::path, fs::path> savedMeshes{};

    p_ecs.Each<
        BasicInfoComponent,
        TransformComponent,
        PhysicsComponent,
        ObjectComponent,
        HierarchyComponent,
        InstanceTypeComponent,
        ColorComponent
    >(
        [&](EntityECS entity,
            BasicInfoComponent& basic,
            TransformComponent& transform,
            PhysicsComponent& physics,
            ObjectComponent& object,
            HierarchyComponent& hierarchy,
            InstanceTypeComponent& instanceType,
            ColorComponent& colorComp)
        {
            fs::path from = object.OBJmesh->getMeshPath().lexically_normal();

            fs::path to;

            auto it = savedMeshes.find(from);

            if (it != savedMeshes.end()) {
                to = it->second;
            }
            else {
                std::string newName = std::to_string(entity);

                to = fs::path(meshFilesPath) / (newName + from.extension().string());

                if (from.lexically_normal() != to.lexically_normal()) {
                    fs::copy_file(
                        from,
                        to,
                        fs::copy_options::overwrite_existing
                    );
                }

                savedMeshes.emplace(from, to);
            }

            file << "-\n";

            file << "Name: " << basic.Name << "\n";
            file << "Anchored: " << physics.anchored << "\n";

            file << "Size: " << transform.transform.Size << "\n";
            file << "Orientation: " << transform.transform.Orientation << "\n";
            file << "Position: " << transform.transform.Position << "\n";

            file << "Color: " << colorComp.color << "\n";

            file << "CanDraw: " << object.canDraw << "\n";

            file << "UniqueID: " << entity << "\n";

            file << "ParentID: " << hierarchy.parent << "\n";

            file << "MeshFile: " << to.filename().string() << "\n";

            file << "InstanceType: " << static_cast<int>(instanceType.InstanceType) << '\n';

            file << "END\n";
        }
    );

    file.close();
}

EntityECS AddAMesh(
    ECS& ecs,
    EntityECS world,
    Window& window,
    const fs::path& Path,
    const std::string& Name,
    BML::Vector3 pos,
    BML::Vector3 Size,
    BML::Int3 color,
    bool Selec,
    bool LiteralPath,
    bool UsesTexture
) {
    Transform transform;
    transform.Position = pos;
    transform.Size = Size;

    EntityECS entity = ecs.createEntity();

    BasicInfoComponent basicComp;
    ColorComponent colorComp;
    TransformComponent transformComp;
    PhysicsComponent physicsComp;
    ObjectComponent objectComp;
    EditorSettingsComponent editorComp;
    HierarchyComponent hierarcyComp;
    TextureComponent textureComp;
    InstanceTypeComponent instTypeComp;

    instTypeComp.InstanceType = BoronCore::Enums::InstanceType::Object;

    editorComp.isVisibleInExplorer = true;

    basicComp.Name = Name;

    colorComp.color = color;

    transformComp.transform = transform;

    physicsComp.anchored = true;

    hierarcyComp.parent = world;

    MeshStruct meshStruct{};

    #ifdef BGE_WIN
        Dx11Renderer* dx11 = dynamic_cast<Dx11Renderer*>(window.getGraphics().get());

        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
            meshStruct.device.dx11Device = dx11->getDevice();
        }
    #endif
    
    #ifdef BGE_VULKAN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            VulkanRender* vulkan = dynamic_cast<VulkanRender*>(window.getGraphics().get());

            meshStruct.device.vkDevice = vulkan->getDevice();
            meshStruct.physicalDevice = vulkan->getPhysicalDevice();
            meshStruct.commandPool = vulkan->getCommandPool();
            meshStruct.graphicsQueue = vulkan->getGraphicsQueue();
        }
    #endif

    if (!LiteralPath) {
        objectComp.OBJmesh = Mesh::Load(assets / Path, meshStruct);
    }
    else {
        objectComp.OBJmesh = Mesh::Load(Path, meshStruct);
    }

    #ifdef BGE_VULKAN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            if (UsesTexture) {
                fs::path fullPath = textures / "TestTexture.png";

                textureComp.texture = new Texture();

                textureComp.texture->LoadVK(
                    fullPath,
                    *window.getGraphics()
                );
            }
        }
    #endif

    ecs.AddComponent(entity, basicComp);
    ecs.AddComponent(entity, colorComp);
    ecs.AddComponent(entity, transformComp);
    ecs.AddComponent(entity, physicsComp);
    ecs.AddComponent(entity, objectComp);
    ecs.AddComponent(entity, hierarcyComp);
    ecs.AddComponent(entity, editorComp);
    ecs.AddComponent(entity, textureComp);
    ecs.AddComponent(entity, instTypeComp);

#ifdef BGE_VULKAN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        if (UsesTexture) {
            VulkanRender* vulkan = dynamic_cast<VulkanRender*>(window.getGraphics().get());

            vulkan->UpdateDescriptorSets(ecs);
        }
    }
#endif

    return entity;
}

void SaveProject::Load(ECS& p_ecs, Window& p_window, EntityECS p_world) {
    CreateInfo("Loading project path: ", savings / g_projectName / "save.bge");
    
    #if INEDITOR == 1
        std::ifstream file(savings / g_projectName / "save.bge"); //Ineditor
    #else
        std::filesystem::path exePath = std::filesystem::current_path(); //In the game

        std::ifstream file( exePath / "Game" / "save.bge" );
    #endif

    if (!file.is_open()) {
        CreateInfo("File not found");
        return;
    }

    struct PendingParent {
        EntityECS child{};
        EntityECS oldParent{};
    };

    std::vector<PendingParent> pendingParents;

    std::unordered_map<EntityECS, EntityECS> entityIDMap;

    std::string line;

    std::string loadedName;
    BML::Vector3 loadedPos(0, 0, 0);
    BML::Vector3 loadedSize(1, 1, 1);
    BML::Vector3 loadedOrientation(0, 0, 0);

    std::string loadedMeshFile;

    EntityECS loadedUniqueID = 0;
    EntityECS loadedParentID = 0;

    BML::Int3 loadedColor(255, 255, 255);

    bool loadedAnchored = true;
    bool loadedCanDraw = true;

    BoronCore::Enums::InstanceType loadedInstanceType = BoronCore::Enums::InstanceType::Object;

    while (std::getline(file, line)) {
        if (line == "-") {
            continue;
        }

        if (line.rfind("Name:", 0) == 0) {
            loadedName = line.substr(6);
        } else if (line.rfind("Position:", 0) == 0) {
            std::string data = line.substr(10);

            std::replace(
                data.begin(),
                data.end(),
                ',',
                ' '
            );

            std::stringstream ss(data);

            ss >> loadedPos.x()
                >> loadedPos.y()
                >> loadedPos.z();
        } else if (line.rfind("Size:", 0) == 0) {
            std::string data = line.substr(6);

            std::replace(
                data.begin(),
                data.end(),
                ',',
                ' '
            );

            std::stringstream ss(data);

            ss >> loadedSize.x()
                >> loadedSize.y()
                >> loadedSize.z();
        } else if (line.rfind("Orientation:", 0) == 0) {
            std::string data = line.substr(13);

            std::replace(
                data.begin(),
                data.end(),
                ',',
                ' '
            );

            std::stringstream ss(data);

            ss >> loadedOrientation.x()
                >> loadedOrientation.y()
                >> loadedOrientation.z();
        } else if (line.rfind("MeshFile:", 0) == 0) {
            loadedMeshFile = line.substr(10);
        } else if (line.rfind("UniqueID:", 0) == 0) {
            loadedUniqueID =
                static_cast<EntityECS>(
                    std::stoul(line.substr(10))
                    );
        } else if (line.rfind("Color:", 0) == 0) {
            std::string data = line.substr(6);

            std::replace(
                data.begin(),
                data.end(),
                ',',
                ' '
            );

            std::stringstream ss(data);

            int r, g, b;

            ss >> r >> g >> b;

            loadedColor = BML::Int3(r, g, b);
        }
        else if (line.rfind("Anchored:", 0) == 0) {
            loadedAnchored =
                std::stoi(line.substr(9)) != 0;
        }
        else if (line.rfind("CanDraw:", 0) == 0) {
            loadedCanDraw =
                std::stoi(line.substr(8)) != 0;
        }
        else if (line.rfind("ParentID:", 0) == 0) {
            loadedParentID =
                static_cast<EntityECS>(
                    std::stoul(line.substr(10))
                    );
        }
        else if (line.rfind("InstanceType:", 0) == 0) {
            int value = std::stoi(line.substr(14));

            loadedInstanceType =
                static_cast<BoronCore::Enums::InstanceType>(value);
        }
        else if (line == "END") {
            if (loadedInstanceType != BoronCore::Enums::InstanceType::Object &&
                loadedInstanceType != BoronCore::Enums::InstanceType::Instance)
            {
                std::cerr
                    << "Unsupported InstanceType!: "
                    << static_cast<int>(loadedInstanceType)
                    << '\n';

                loadedName.clear();
                loadedMeshFile.clear();
                loadedUniqueID = 0;
                loadedParentID = 0;

                continue;
            }

            fs::path meshPath =
                savings /
                g_projectName /
                "MeshFiles" /
                loadedMeshFile;

            if (!fs::exists(meshPath)) {
                std::cerr
                    << "Mesh does not exist: "
                    << meshPath
                    << '\n';

                continue;
            }

            EntityECS entity = AddAMesh(
                p_ecs,
                p_world,
                p_window,
                meshPath,
                loadedName,
                loadedPos,
                loadedSize,
                loadedColor,
                false,
                true,
                false
            );

            if (entity == 0) {
                continue;
            }

            entityIDMap[loadedUniqueID] = entity;

            auto& transform = p_ecs.GetComponent<TransformComponent>(entity);
            transform.transform.Orientation = loadedOrientation;

            auto& physics = p_ecs.GetComponent<PhysicsComponent>(entity);
            physics.anchored = loadedAnchored;

            auto& object = p_ecs.GetComponent<ObjectComponent>(entity);
            object.canDraw = loadedCanDraw;

            if (loadedParentID !=
                static_cast<EntityECS>(-1))
            {
                pendingParents.push_back({
                    entity,
                    loadedParentID
                    }
                );
            }

            loadedName.clear();
            loadedMeshFile.clear();

            loadedPos = { 0, 0, 0 };
            loadedSize = { 1, 1, 1 };
            loadedOrientation = { 0, 0, 0 };

            loadedUniqueID = 0;
            loadedParentID = static_cast<EntityECS>(-1);

            loadedColor = { 255, 255, 255 };

            loadedAnchored = true;
            loadedCanDraw = true;

            loadedInstanceType = BoronCore::Enums::InstanceType::Instance;
        }
    }

    file.close();

    for (const PendingParent& pending : pendingParents) {
        auto parentIt = entityIDMap.find(pending.oldParent);

        if (parentIt == entityIDMap.end())
        {
            p_ecs.GetComponent<HierarchyComponent>(pending.child).parent = p_world;

            continue;
        }

        EntityECS child = pending.child;
        EntityECS parent = parentIt->second;

        p_ecs.GetComponent<HierarchyComponent>(child).parent = parent;
    }
}