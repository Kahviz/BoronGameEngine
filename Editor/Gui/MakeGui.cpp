#include "MakeGui.h"

#include <algorithm>
#include <map>

#include <imgui.h>
#include <imgui_internal.h>

#include "GLOBALS.h"

#include "GraphicsBackends.h"
#include "Runtime/Engine.h"
#include "Components.h"

#include "Multiplatform/BoronPlatform.h"
#include "Multiplatform/FolderSelect.h"

#include "Widgets/TextFrame.h"
#include "Widgets/InputFrame.h"

struct MeshButton {
    const char* label{};
    const char* name{};

    fs::path path{};
};

void CreatePlusButton(
    EntityECS target,
    EntityECS& selectedInst,
    Image2d& plusbutton,
    bool& plusGuiOpen,
    float screen_w,
    float screen_h
)  {
    float aspect = screen_w / screen_h;
    float size = aspect * 8.0f;
    float padding = ImGui::GetStyle().WindowPadding.x;
    float scrollbarSize = ImGui::GetStyle().ScrollbarSize;

    ImVec2 savedCursor = ImGui::GetCursorPos();

    float itemTopY =
        ImGui::GetItemRectMin().y -
        ImGui::GetWindowPos().y +
        ImGui::GetScrollY();

    ImGui::SetCursorPos(ImVec2(
        ImGui::GetWindowWidth() - size - scrollbarSize - padding * 2.0f,
        itemTopY
    ));

    std::string id = "##plusbutton" + std::to_string(target);

    if (ImGui::ImageButton(id.c_str(),
        plusbutton.GetTexture(),
        ImVec2(size, size)))
    {
        plusGuiOpen = true;
        selectedInst = target;
    }

    ImGui::SetCursorPos(savedCursor);
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
}

static bool InputTextStd(const char* label, std::string& str)
{
    char buf[256];
    strncpy_s(buf, str.c_str(), sizeof(buf));
    buf[255] = '\0';

    if (ImGui::InputText(label, buf, sizeof(buf)))
    {
        str = buf;
        return true;
    }
    return false;
}

static MeshButton meshButtons[] = {
    { "Cube","Cube", assets / "Cube.obj" },
    { "Ball", "Ball", assets / "Ball.obj" },
    { "Cylinder", "Cylinder", assets / "Cylinder.obj"}
};

void MakeChildrenNodes(ECS& ecs, EntityECS parent) {
    ecs.Each<HierarchyComponent, BasicInfoComponent, EditorSettingsComponent>(
        [&](EntityECS entity,
            HierarchyComponent& hierarchy,
            BasicInfoComponent& basic,
            EditorSettingsComponent& editor)
        {
            if (hierarchy.parent != parent) {
                return;
            }

            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;

            if (editor.selected) {
                flags |= ImGuiTreeNodeFlags_Selected;
            }

            bool hasChildren = false;
            
            ecs.Each<HierarchyComponent>(
                [&](EntityECS entity, HierarchyComponent& childHierarchy) {
                    if (childHierarchy.parent == entity) {
                        hasChildren = true;
                    }
                }
            );

            if (!hasChildren) {
                flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
            }

            bool open = ImGui::TreeNodeEx(
                (void*)(uintptr_t)entity,
                flags,
                "%s",
                basic.Name.c_str()
            );

            if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                ecs.Each<EditorSettingsComponent>(
                    [&](EntityECS other, EditorSettingsComponent& otherEditor) {
                        otherEditor.selected = false;
                    }
                );

                editor.selected = true;
            }

            if (open && hasChildren)
            {
                MakeChildrenNodes(ecs, entity);
                ImGui::TreePop();
            }
        }
    );
}

MakeGui::MakeGui() {
    m_robotoFont.Load(m_fontPath.string());
}

void MakeGui::MakeStyle() {
    style.CreateImGuiStyle();
}

void MakeFloat3Edit(EntityECS entity,std::string Name, BML::Vector3& vec) {
    char label[128];

    snprintf(label, sizeof(label), "%s:", (Name).c_str());

    ImGui::Text("%s", label);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80);
    ImGui::InputFloat(("##x" + Name + std::to_string(entity)).c_str(), &vec.x(), 0.0f, 0.0f, "%g", ImGuiInputTextFlags_CharsDecimal);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80);
    ImGui::InputFloat(("##y" + Name + std::to_string(entity)).c_str(), &vec.y(), 0.0f, 0.0f, "%g", ImGuiInputTextFlags_CharsDecimal);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80);
    ImGui::InputFloat(("##z" + Name + std::to_string(entity)).c_str(), &vec.z(), 0.0f, 0.0f, "%g", ImGuiInputTextFlags_CharsDecimal);
}

void MakeGui::MakeIMGui(
    ECS& ecs,
    Window& wnd,
    bool Selec,
    Engine* engine,
    EntityECS world,
    IRenderer* renderer
){ 
    MakeStyle();
    
    if (ImGui::IsAnyItemActive()) {
        g_Typing = true;
    }
    else {
        g_Typing = false;
    }
    
    ImGuiIO& io = ImGui::GetIO();
    ImGuiWindowFlags window_flags = 0;

    static bool Switch = false;
    static bool CanChange = true;

    static ImVec2 LastSize2;
    static ImVec2 LastSize1;

    if (!Switch) {
        LastSize1 = io.DisplaySize;
        Switch = true;

        if (LastSize1.x != LastSize2.x || LastSize1.y != LastSize2.y) {
            CanChange = true;
        }
    }
    else {
        LastSize2 = io.DisplaySize;
        Switch = false;

        if (LastSize1.x != LastSize2.x || LastSize1.y != LastSize2.y) {
            CanChange = true;
        }
    }

    float screen_w = io.DisplaySize.x;
    float screen_h = io.DisplaySize.y;

    float window_w = screen_w / 5.0f;
    float window_h = screen_h / 2.0f;

    if (CanChange) {
        ImGui::SetNextWindowSize(ImVec2(window_w * 1.5f, window_h / 1.7f));

        float desiredX = screen_w - window_w * 1.5f;
        float desiredY = screen_h - screen_h / 3.45f;

        float finalX = ImClamp(desiredX, 0.0f, screen_w - window_w * 1.5f);
        float finalY = ImClamp(desiredY, 0.0f, screen_h - window_h / 2.0f);

        ImGui::SetNextWindowPos(ImVec2(finalX, finalY));
    }

    ImGui::Begin("Properties", nullptr,
        ImGuiWindowFlags_AlwaysHorizontalScrollbar |
        ImGuiWindowFlags_AlwaysVerticalScrollbar
    );
    
    bool anyDrawableSelected = false;

    ecs.Each<BasicInfoComponent, EditorSettingsComponent, TransformComponent, PhysicsComponent>(
        [&](EntityECS entity,
            BasicInfoComponent& basicInfoComp,
            EditorSettingsComponent& editorSettingsComp,
            TransformComponent& transformComp,
            PhysicsComponent& physicsComp)
        {
            if (!editorSettingsComp.selected) {
                return;
            }
            
            ecs.GetComponent<EditorSettingsComponent>(world).selected = false;
            anyDrawableSelected = true;

            ImGui::Text("Name: ");
            ImGui::SameLine();
            InputTextStd("##Name", basicInfoComp.Name);

            if (ImGui::CollapsingHeader("Transform")) {
                MakeFloat3Edit(entity, "Position", transformComp.transform.Position);
                MakeFloat3Edit(entity, "Orientation", transformComp.transform.Orientation);
                MakeFloat3Edit(entity, "Size", transformComp.transform.Size);
            }

            if (ImGui::CollapsingHeader("Physics")) {
                ImGui::Checkbox("Anchored", &physicsComp.anchored);
            }
        }
    );

    if (!anyDrawableSelected &&
        ecs.HasComponent<EditorSettingsComponent>(world) &&
        ecs.GetComponent<EditorSettingsComponent>(world).selected) {
        ImGui::Text("Name: ");
        ImGui::SameLine();
        InputTextStd("##NameWORLD", ecs.GetComponent<BasicInfoComponent>(world).Name);
    }

    ImGui::End();
    
    if (CanChange) {
        CreateInfo("Changing");
        float windowWidth = window_w * 1.5f;
        float windowHeight = window_h / 1.0868f;

        ImGui::SetNextWindowSize(ImVec2(windowWidth, windowHeight));

        float desiredX = screen_w - window_w / 1.006f;
        float desiredY = screen_h / 4.0f;

        float finalX = ImClamp(desiredX, 0.0f, screen_w - windowWidth);
        float finalY = ImClamp(desiredY, 0.0f, screen_h - windowHeight);

        ImGui::SetNextWindowPos(ImVec2(finalX, finalY));
    }
    ImGui::Begin("Explorer", nullptr,
        ImGuiWindowFlags_AlwaysHorizontalScrollbar |
        ImGuiWindowFlags_AlwaysVerticalScrollbar
    );

    static Image2d plusbutton;

    plusbutton.LoadImGuiImage(renderer, textures / "PlusIcon.png");

    static bool plusGuiOpen = false;
    static EntityECS selectedInst = 0;

    std::string WorldName = ecs.GetComponent<BasicInfoComponent>(world).Name + " ##world";

    bool worldNodeOpen = ImGui::TreeNodeEx(
        WorldName.c_str(),
        ImGuiTreeNodeFlags_OpenOnArrow
    );

    if (ImGui::IsItemClicked()) {
        ecs.DeselectAll();

        ecs.GetComponent<EditorSettingsComponent>(world).selected = true;
    }

    if (ecs.GetComponent<EditorSettingsComponent>(world).selected) {
        CreatePlusButton(world, selectedInst, plusbutton, plusGuiOpen, screen_w, screen_h);
    }

    if (worldNodeOpen)
    {
        ecs.Each<EditorSettingsComponent, BasicInfoComponent, HierarchyComponent>(
            [&](EntityECS entity,
                EditorSettingsComponent& editorSettingsComp,
                BasicInfoComponent& basicInfoComp,
                HierarchyComponent& hierarchy)
            {
                if (hierarchy.parent != world)
                    return;

                if (!editorSettingsComp.isVisibleInExplorer)
                    return;

                ImGuiTreeNodeFlags flags =
                    ImGuiTreeNodeFlags_OpenOnArrow;

                bool nodeOpen = ImGui::TreeNodeEx(
                    (void*)(uintptr_t)entity,
                    flags,
                    "%s",
                    basicInfoComp.Name.c_str()
                );

                bool clicked = ImGui::IsItemClicked();

                if (editorSettingsComp.selected)
                {
                    CreatePlusButton(
                        entity,
                        selectedInst,
                        plusbutton,
                        plusGuiOpen,
                        screen_w,
                        screen_h
                    );
                }

                if (clicked)
                {
                    ecs.DeselectAll();
                    editorSettingsComp.selected = true;
                }

                if (nodeOpen)
                {
                    MakeChildrenNodes(ecs, entity);
                    ImGui::TreePop();
                }
            }
        );

        ImGui::TreePop();
    }
    ImGui::End();

    if (plusGuiOpen && selectedInst) {
        ImGui::SetNextWindowSize(ImVec2(200, 300), ImGuiCond_Once);
        ImGui::Begin("Add a instance", &plusGuiOpen);

        if (ImGui::Selectable("Part")) {
            EntityECS inst = engine->AddAMesh(
                ecs, assets / "Cube.obj", "Part", { 0,5,0 }, { 2,2,2 }, false, false,true
            );
            if (selectedInst && inst) {
                ecs.GetComponent<HierarchyComponent>(inst).parent = selectedInst;
            }
            plusGuiOpen = false;
        }
        if (ImGui::Selectable("Script")) {
            CreateError("Not making this a while bec of ecs...");
        }

        ImGui::End();
    }

    if (CanChange) {

        ImGui::SetNextWindowSize(ImVec2(screen_w - window_w * 1.5f, screen_h / 4.0f), ImGuiCond_Always);

        ImGui::SetNextWindowPos(ImVec2(0, screen_h - screen_h / 4.0f), ImGuiCond_Always);
    }

    if (ImGui::Begin("Console", nullptr)) {
        for (const ConsoleLine& line : engine->m_console.getConsoleLog()) {
            bool usedCustomColor = false;

            if (line.type == Boron::Enums::ConsoleLineType::Error) {
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 0, 0, 255));
                usedCustomColor = true;
            }

            if (line.type == Boron::Enums::ConsoleLineType::Warning) {
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 0, 255));
                usedCustomColor = true;
            }

            ImGui::TextUnformatted(line.timestamp.c_str());
            ImGui::SameLine();
            ImGui::TextUnformatted(line.text.c_str());

            if (usedCustomColor) {
                ImGui::PopStyleColor();
            }
        }
        
        if (engine->m_console.isWrited()) {
            ImGui::SetScrollHereY(1.0f);
        }
    }

    ImGui::End();

    if (CanChange) {

        ImGui::SetNextWindowSize(ImVec2(screen_w, screen_h / 4.0f), ImGuiCond_Always);

        ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
    }

    static bool openFileBrowser = false;
    static bool Downloads = false;
    static fs::path currentPath = fs::current_path();

    if (Downloads == false)
    {
        #ifdef _WIN32
            char* userProfile = nullptr;
            size_t len = 0;

            if (_dupenv_s(&userProfile, &len, "USERPROFILE") == 0 && userProfile)
            {
                currentPath = fs::path(userProfile) / "Downloads";
                free(userProfile);
            }
            else
            {
                currentPath = fs::current_path();
            }
        #else
            const char* home = std::getenv("HOME");

            if (home)
                currentPath = fs::path(home) / "Downloads";
            else
                currentPath = fs::current_path();
        #endif

        Downloads = true;
    }

    if (ImGui::Begin("BoronEngine", nullptr)) {
        if (ImGui::BeginTabBar("##TABS")) {
            if (ImGui::BeginTabItem("Home")) {
                if (ImGui::Button("Move",ImVec2(screen_w / 15,screen_h / 10))) {
                    
                }

                ImGui::EndTabItem();
            }
            
            if (ImGui::BeginTabItem("Import")) {
                if (ImGui::Button("Import From path", ImVec2(screen_w / 15, screen_h / 10))) {
                    openFileBrowser = true;
                }
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    if (openFileBrowser)
    {
        ImGui::Begin("Select File", &openFileBrowser);

        ImGui::Text("%s", currentPath.string().c_str());

        if (currentPath.has_parent_path())
        {
            if (ImGui::Button(".."))
            {
                currentPath = currentPath.parent_path();
            }
        }

        for (const auto& entry : fs::directory_iterator(currentPath))
        {
            std::string name = entry.path().filename().string();

            if (entry.is_directory())
            {
                if (ImGui::Selectable((name + "/").c_str()))
                {
                    currentPath = entry.path();
                }
            }
            else
            {
                std::string ext = entry.path().extension().string();

                std::transform(
                    ext.begin(),
                    ext.end(),
                    ext.begin(),
                    [](unsigned char c) { return std::tolower(c); }
                );

                if (ext != ".obj" &&
                    ext != ".fbx" &&
                    ext != ".gltf" &&
                    ext != ".glb" &&
                    ext != ".dae" &&
                    ext != ".3ds" &&
                    ext != ".blend")
                {
                    continue;
                }

                if (ImGui::Selectable(name.c_str()))
                {
                    std::string selectedFile = entry.path().string();

                    std::cout << "Selected: " << selectedFile << '\n';

                    openFileBrowser = false;

                    std::string path = selectedFile;
                    std::string name = fs::path(selectedFile).stem().string();

                    engine->AddAMesh(ecs, path, name, { 0,5,0 }, { 10,10,10 }, false, true, true);
                }
            }
        }

        ImGui::End();
    }

    CanChange = false;

    ImGui::End();
}

void MakeGui::MakeIMViewPort(Window& wnd) {
    static Borongui::Frame boronViewport{};

    boronViewport.setSize(500, 500);
    boronViewport.loadTexture(textures / "Placeholder.png", *wnd.getGraphics());
    boronViewport.setZIndex(100);

    ImGuiIO& io = ImGui::GetIO();

    float screen_w = io.DisplaySize.x;
    float screen_h = io.DisplaySize.y;

    float mainTabHeight = screen_h / 4.0f;
    float consoleHeight = screen_h / 4.0f;
    float rightPanelWidth = screen_w * 0.30f;

    ImGui::SetNextWindowPos(ImVec2(0.0f, mainTabHeight), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(screen_w - rightPanelWidth,screen_h - mainTabHeight - consoleHeight), ImGuiCond_Once);

    ImGui::Begin("Viewport", nullptr);

    ImVec2 size = ImGui::GetContentRegionAvail();

    if (size.x > 0.0f && size.y > 0.0f) {
        int width = static_cast<int>(size.x);
        int height = static_cast<int>(size.y);

        if (width != viewport_width || height != viewport_height) {
            viewport_width = static_cast<float>(width);
            viewport_height = static_cast<float>(height);

            wnd.getGraphics()->ReSizeViewport(width, height);
        }
    }

    auto* viewport = wnd.getGraphics()->getViewport();

    if (viewport) {
        #if DIRECTX11 == 1
                auto tex = viewport->GetTextureComPtr();
                if (tex) {
                    ImGui::Image((ImTextureID)tex.Get(), size);
                }
        #endif

        #if VULKAN == 1
                boronViewport.getTexture().getSampler() = wnd.getGraphics()->getViewport()->getSampler();
                boronViewport.getTexture().getImageView() = wnd.getGraphics()->getViewport()->getImageView();
                boronViewport.getTexture().getImage() = wnd.getGraphics()->getViewport()->getImage();

                ImGui::Image(viewport->getImGuiTexture(), size);
        #endif
    }


    BoronGui::SubmitWidget(boronViewport);
    ImGui::End();
}

void MakeGui::CreateErrorPopUp(IRenderer* renderer, Image2d& image2d, const std::string& errormsg, const float duration) {
    fs::path fullPath = textures / "ErrorIcon.png";

    image2d.LoadImGuiImage(renderer, fullPath);

    Image image{};
    image.image2d = image2d;
    image.duration = duration;
    image.reason = errormsg;
    images.push_back(image);
}

bool MakeGui::MakeDashBoard(IRenderer* renderer) {
    bool openProject = false;
    static bool showConfigWindow = false;
    static bool showProjectsWindow = false;
    static bool showNewProjectWindow = false;

    MakeStyle();

    float sw = static_cast<float>(screen_width);
    float sh = static_cast<float>(screen_height);

    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);

    static Borongui::Frame backround{};

    backround.setPosition({ 0,0 });
    backround.setSize({ sw,sh });
    backround.setHoverColor({ 0,0,0,1.0f });
    backround.setClickColor({ 0,0,0,1.0f });
    backround.setCanDrag(false);
    backround.setRounding(0.0f);
    backround.setZIndex(2);
    backround.setCanBeFocused(false);

    BoronGui::SubmitWidget(backround);

    static Borongui::Frame sideBar{};

    sideBar.setPosition({ 0,0 });
    sideBar.setSize({ sw / 6, sh });
    sideBar.setColor({ 50, 50, 50, 0.5f });
    sideBar.setHoverColor({ 50, 50, 50, 0.5f });
    sideBar.setClickColor({ 50, 50, 50, 0.5f });
    sideBar.setCanDrag(false);
    sideBar.setRounding(0.0f);
    sideBar.setZIndex(2);
    sideBar.setCanBeFocused(false);

    BoronGui::SubmitWidget(sideBar);

    //SidebarElements
    BML::Vec2 sidebarElementSize = BML::Vec2(sw / 8, sh / 12);

    static Borongui::TextFrame projectsButton{};

    projectsButton.setPosition((sideBar.getSize().x() - sidebarElementSize.x()) / 2, 0);
    projectsButton.setSize({ sidebarElementSize });
    projectsButton.setColor({ 50, 50, 50, 0.3f });
    projectsButton.setHoverColor({ 50, 50, 50, 0.3f });
    projectsButton.setClickColor({ 50, 50, 50, 0.3f });
    projectsButton.setCanDrag(false);
    projectsButton.setZIndex(3);

    projectsButton.getText().setTextColor({ 255.0f, 255.0f, 255.0f, 1.0f });
    projectsButton.getText().setFont(m_robotoFont);
    projectsButton.getText().setText("Projects");
    projectsButton.getText().setZIndex(4);
    projectsButton.updatePosition();

    BoronGui::SubmitWidget(projectsButton);
    BoronGui::SubmitWidget(projectsButton.getText());

    BML::Vec2 NewProjectSize = BML::Vec2(sw / 8, sh / 16);

    static Borongui::TextFrame newProjectButton{};

    newProjectButton.setPosition({(sw - NewProjectSize.x()) * 0.5f, (sh - NewProjectSize.y()) * 0.5f - sh * 0.08f});
    newProjectButton.setSize({ NewProjectSize });
    newProjectButton.setColor({100, 200, 0, 1.0f});
    newProjectButton.setHoverColor({100, 275, 0, 1.0f});
    newProjectButton.setClickColor({100, 150, 0, 1.0f});
    newProjectButton.setZIndex(3);
    newProjectButton.setCanDrag(false);
    newProjectButton.getText().setTextColor({ 255.0f, 255.0f, 255.0f, 1.0f });
    newProjectButton.getText().setFont(m_robotoFont);
    newProjectButton.getText().setText("New Project");
    newProjectButton.getText().setZIndex(4);
    newProjectButton.updatePosition();

    BoronGui::SubmitWidget(newProjectButton);
    
    static bool openProjectScreen = false;

    if (newProjectButton.isClicked() || openProjectScreen) {
        openProjectScreen = true;

        static Borongui::Frame createBackround{};

        createBackround.setPositionPersentage(0.4f, 0.35f);
        createBackround.setSize({ sw / 5, sh / 3 });
        createBackround.setColor({ 85, 90, 60, 1.0f });
        createBackround.setHoverColor({ 85, 90, 55,1.0f });
        createBackround.setClickColor({ 85, 90, 50,1.0f });
        createBackround.setCanDrag(false);
        createBackround.setZIndex(4);
        createBackround.setCanBeFocused(false);

        BoronGui::SubmitWidget(createBackround);

        static Borongui::InputFrame nameInputFrame{};

        nameInputFrame.setPositionPersentage(0.44f, 0.6f);
        nameInputFrame.setSize({ NewProjectSize });
        nameInputFrame.setColor({ 89, 97, 91, 1.0f });
        nameInputFrame.setHoverColor({ 90, 90, 90, 1.0f });
        nameInputFrame.setClickColor({ 50, 50, 60, 1.0f });
        nameInputFrame.setCanDrag(false);
        nameInputFrame.setZIndex(6);
        nameInputFrame.getText().setTextColor({ 255.0f, 255.0f, 255.0f, 1.0f });
        nameInputFrame.getText().setFont(m_robotoFont);
        nameInputFrame.getText().setZIndex(7);
        nameInputFrame.setLabel("Name: ");
        nameInputFrame.updatePosition();
        nameInputFrame.update();
        newProjectButton.getText().setVisible(false);

        BoronGui::SubmitWidget(nameInputFrame);
        BoronGui::SubmitWidget(nameInputFrame.getText());


        static Borongui::TextFrame createButton{};

        createButton.setPositionPersentage(0.44f, 0.375f);
        createButton.setSize({ NewProjectSize });
        createButton.setColor({ 100, 200, 0, 1.0f });
        createButton.setHoverColor({ 100, 275, 0, 1.0f });
        createButton.setClickColor({ 100, 150, 0, 1.0f });
        createButton.setZIndex(5);
        createButton.setCanDrag(false);
        createButton.getText().setTextColor({ 255.0f, 255.0f, 255.0f, 1.0f });
        createButton.getText().setFont(m_robotoFont);
        createButton.getText().setText("Create");
        createButton.getText().setZIndex(7);
        createButton.updatePosition();

        if (createButton.isClicked() && !nameInputFrame.getInput().empty()) {
            showNewProjectWindow = true;

            showProjectsWindow = false;
            showConfigWindow = false;

            g_projectName = nameInputFrame.getInput();
            CreateInfo("Creating project, name: ", g_projectName);
        }

        BoronGui::SubmitWidget(createButton);
        BoronGui::SubmitWidget(createButton.getText());
    }
    else {
        newProjectButton.getText().setVisible(true);
    }
    
    BoronGui::SubmitWidget(newProjectButton.getText());

    if (showNewProjectWindow) {
        openProject = true;
    }

    BML::Vec2 buttonSize = BML::Vec2(sw / 8, sh / 12);

    static std::map<std::string, Borongui::Frame> projectButtons{};

    if (projectsButton.wasClicked()) {
        Mouse::resetMouseButtons();

        std::string picked{};
        
        Multiplatform::SelectFolderPopUp(picked);

        while (!picked.empty() && (picked.back() == '\n' || picked.back() == '\r')) {
            picked.pop_back();
        }

        if (!picked.empty()) {
            g_projectName = picked;
            openProject = true;
        }
    }

    return openProject;
}

void MakeGui::RenderPopUps(float deltatime) {
    int renderIndex = 0;

    for (auto it = images.begin(); it != images.end();) {
        std::string windowName = "##Popup" + std::to_string(renderIndex);

        float popupWidth = screen_width / 4.0f;
        float popupHeight = screen_height / 5.0f;

        ImGui::SetNextWindowSize(ImVec2(popupWidth, popupHeight));

        float overlapOffset = 15.0f;

        ImGui::SetNextWindowPos(
            ImVec2(
                screen_width * 0.5f,
                50.0f + renderIndex * overlapOffset
            ),
            ImGuiCond_Always,
            ImVec2(0.5f, 0.0f)
        );

        ImGui::Begin(
            windowName.c_str(),
            nullptr,
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoMove
        );

        ImVec2 windowSize = ImGui::GetWindowSize();

        float aspect = screen_width / screen_height;
        float size = aspect * 100.0f;

        ImGui::SetCursorPos(ImVec2(
            screen_width / 30,
            (windowSize.y - size) * 0.5f
        ));

        it->image2d.Draw(ImVec2(size, size));

        ImGui::SameLine();

        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "%s", it->reason.c_str());
        ImGui::End();

        it->duration -= deltatime;

        if (it->duration <= 0.0f) {
            it = images.erase(it);
        }
        else {
            ++it;
        }

        renderIndex++;
    }
}