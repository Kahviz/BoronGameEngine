#include "BoronGui.h"
#include "BGE_ASSERTS.h"
#include "Logger/Logger.h"
#include "Backends/IBackend.h"

#include "Mouse/Mouse.h"
#include <FontDrawingStruct.h>

std::vector<Borongui::Widget*> BoronGui::s_widgets{};

std::vector<Vertex2d> BoronGui::s_vertices{};
std::vector<uint32_t> BoronGui::s_indicies{};
std::vector<Borongui::FontDrawingStruct> BoronGui::s_texts{};

std::unique_ptr<BoronGuiBackends::IBackend> BoronGui::s_backend{};
Borongui::Font BoronGui::s_font{};

std::unique_ptr<Borongui::IFontRenderer> BoronGui::s_fontRenderer = Borongui::Creators::CreateFontRenderer();
std::unique_ptr<Borongui::IFontLoader> BoronGui::s_fontLoader = Borongui::Creators::CreateFontLoader();

bool BoronGui::s_inited = false;

void BoronGui::UpdatePerFrameOBJ(Borongui::PerFrameStruct& p_perFrameStuct) {
    s_backend->UpdatePerFrameOBJ(p_perFrameStuct);
}

void BoronGui::InitBoronGui(Borongui::BoronGuiNeedsStruct& p_boronGuiNeeds) {
	bool Inited = false;

	#if VULKAN == 1
        s_backend = std::make_unique<Borongui::BoronGui_implVulkan>();
		Inited = true;
	#endif

	#if DIRECTX11 == 1
        s_backend = std::make_unique<Borongui::BoronGui_implDX11>();
        Inited = true;
	#endif

	if (Inited) {
        s_backend->SetBoronGuiNeeds(p_boronGuiNeeds);
        s_backend->Init();
        s_inited = true;

        fs::path fontPath = fonts / "RobotoFont.ttf";

        s_font.Load(fontPath.string());

		CreateInfo("Initing BoronGui was succesful");

        s_fontRenderer->Init();
	}
}

void BoronGui::SubmitWidget(Borongui::Widget& p_widget) {
    if (!BGE_ASSERT_PTR(&p_widget, "Widget cannot be nullptr!")) {
        return;
    }

    s_widgets.push_back(&p_widget);
}

void BoronGui::EndFrame() {
    s_indicies.clear();
    s_vertices.clear();

    s_widgets.clear();
}

void BoronGui::Destroy() {
    if (s_inited) {
        s_backend->Destroy();
    }
    else {
        CreateWarning("Cannot destroy borongui because its not inited");
    }
}

void BoronGui::ReSizeViewport(GPUVector2 p_newSize) {
    if (s_inited) {
        s_backend->ReSizeViewport(p_newSize);
        s_fontRenderer->ReSize(p_newSize);
    }
    else {
        CreateWarning("Cannot resize viewport because its not inited");
    }
}

static bool checkAABB(BML::Vec2 p_a, Borongui::Widget& p_widget) {
	return (
		p_a.x() >= p_widget.m_position.x() &&
		p_a.x() <= p_widget.m_position.x() + p_widget.m_size.x() &&
		p_a.y() >= p_widget.m_position.y() &&
		p_a.y() <= p_widget.m_position.y() + p_widget.m_size.y()
	); //Ty google <:
}

void BoronGui::DrawWidgets() {
    static bool isDragging = false;
    static bool isUsing = false;

    isUsing = false;

    int biggestZindex = -1;

    for (Borongui::Widget* widget : s_widgets) {
        if (widget->m_zIndex > biggestZindex) {
            biggestZindex = widget->m_zIndex;
        }
    }

    std::sort(s_widgets.begin(), s_widgets.end(),
        [](Borongui::Widget* a, Borongui::Widget* b) {
            if (a->m_bringToFront != b->m_bringToFront) {
                return !a->m_bringToFront;
            }

            return a->m_zIndex < b->m_zIndex;
        }
    );

    for (auto it = s_widgets.rbegin(); it != s_widgets.rend(); ++it) { //input loop
        Borongui::Widget* widget = *it;

        if (!widget->m_enabled) {
            continue;
        }

        widget->m_isHovered = false;

        BML::Vec2 mousePos = Mouse::getMousePos();

        mousePos = BML::Vec2(mousePos.x(), screen_height - mousePos.y());

        if (checkAABB(mousePos, *widget) && !isUsing) {
            widget->m_isHovered = true;
            isUsing = true;

            if (Mouse::isLeftClicked() && !isDragging) {
                isDragging = true;

                widget->m_previousZIndex = widget->m_zIndex;
                widget->m_zIndex = biggestZindex + 1;
                widget->m_isDragging = true;
                widget->m_isClicked = true;
            }
        }

        if (widget->m_isDragging) {
            bool stopDragging = !Mouse::isLeftClicked();

            if (stopDragging) {
                widget->m_isClicked = false;
            }

            if (widget->m_canDrag) {
                BML::Vec2 moveDist = BML::Vec2(Mouse::getDelta().x(),-Mouse::getDelta().y());

                widget->m_position += moveDist;

                for (Borongui::Widget* child : widget->getChildren()) {
                    child->m_position += moveDist;
                }
            }

            if (stopDragging) {
                widget->m_zIndex = widget->m_previousZIndex;
                widget->m_isDragging = false;
                isDragging = false;
            }
        }
    }

    std::sort(s_widgets.begin(), s_widgets.end(), //z-Index sorting
        [](Borongui::Widget* a, Borongui::Widget* b) {
            return a->m_zIndex < b->m_zIndex;
        }
    );

    for (auto it = s_widgets.begin(); it != s_widgets.end(); ++it) { //rendering loop
        Borongui::Widget* widget = *it;

        if (!widget->m_visible || !widget->m_enabled) {
            continue;
        }

        Borongui::Text* text = dynamic_cast<Borongui::Text*>(widget);

        if (text) {
            for (auto& vertex : text->getTextLayout().getVertices()) {
                vertex.guiPos = { text->getPosition().x(), text->getPosition().y() };
            }

            Borongui::FontLoadingStruct fontLoadingStruct{};

            #if DIRECTX11 == 1
                fontLoadingStruct.device = s_backend->getBoronGuiNeeds().device.Get();
            #endif
            #if VULKAN == 1
                fontLoadingStruct.device = s_backend->getBoronGuiNeeds().device;
            #endif

            fontLoadingStruct.font = text->getFont();

            if (!s_fontLoader->isLoaded()) {
                s_fontLoader->load(fontLoadingStruct);
            }

            Borongui::FontDrawingStruct fontDrawingStruct{};

            fontDrawingStruct.text = *text;
            fontDrawingStruct.fontLoader = s_fontLoader.get();

            s_texts.push_back(fontDrawingStruct);

            continue;
        }

        uint32_t vertexOffset = static_cast<uint32_t>(s_vertices.size());

        GPUVector4 color = GPUVector4(widget->getColor().x() / 255.0f, widget->getColor().y() / 255.0f,widget->getColor().z() / 255.0f, widget->getColor().w());

        if (widget->isClicked()) {
            color = GPUVector4(widget->getClickColor().x() / 255.0f, widget->getClickColor().y() / 255.0f,
                widget->getClickColor().z() / 255.0f, widget->getClickColor().w()
            );
        }
        else if (widget->isHovered()) {
            color = GPUVector4(widget->getHoverColor().x() / 255.0f, widget->getHoverColor().y() / 255.0f,
                widget->getHoverColor().z() / 255.0f, widget->getHoverColor().w()
            );
        }

        for (auto& vertex : widget->getVertices()) {
            Vertex2d guiVertex{};

            guiVertex.color = color;
            guiVertex.pos = vertex.pos;
            guiVertex.size = GPUVector2(widget->getSize().x(), widget->getSize().y());
            guiVertex.rounding = widget->getRounding();
            guiVertex.guiPos = GPUVector2(widget->getPosition().x(), widget->getPosition().y());
            guiVertex.textureID = widget->m_textureID;
            guiVertex.uv = vertex.uv;

            s_vertices.push_back(guiVertex);
        }

        for (auto index : widget->getIndices()) {
            s_indicies.push_back(vertexOffset + index);
        }
    }
    
    s_backend->UploadBatch(s_vertices, s_indicies);
    s_backend->DrawBatch();

    for (const auto& text : s_texts) {
        s_fontRenderer->DrawText(text);
    }

    s_texts.clear();
}

std::unique_ptr<BoronGuiBackends::IBackend>& BoronGui::getBackend() {
    return s_backend;
}

const std::vector<Borongui::Widget*>& BoronGui::getWidgets() {
    return s_widgets;
}

const bool& BoronGui::isInited() {
    return s_inited;
}
