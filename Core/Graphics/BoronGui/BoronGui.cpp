#include "BoronGui.h"
#include "BGE_ASSERTS.h"
#include "Logger/Logger.h"
#include "Backends/IBackend.h"

#include "Mouse/Mouse.h"
#include "FontDrawingStruct.h"
#include "GraphicsAPI.h"

std::vector<Borongui::Widget*> BoronGui::s_widgets{};

std::vector<Vertex2d> BoronGui::s_vertices{};
std::vector<uint32_t> BoronGui::s_indicies{};
std::vector<Borongui::FontDrawingStruct> BoronGui::s_texts{};

std::unique_ptr<BoronGuiBackends::IBackend> BoronGui::s_backend{};
Borongui::Font BoronGui::s_font{};

std::unique_ptr<Borongui::IFontRenderer> BoronGui::s_fontRenderer = nullptr;
std::unique_ptr<Borongui::IFontLoader> BoronGui::s_fontLoader = nullptr;

bool BoronGui::s_inited = false;

BoronCore::IEvent BoronGui::s_resizeWidgetEvent{};

void BoronGui::UpdatePerFrameOBJ(Borongui::PerFrameStruct& p_perFrameStuct) {
    s_backend->UpdatePerFrameOBJ(p_perFrameStuct);
}

void BoronGui::InitBoronGui(Borongui::BoronGuiNeedsStruct& p_boronGuiNeeds) {
    s_resizeWidgetEvent.setEventType(BoronCore::Enums::EventType::ReSizeWidget);

    s_fontRenderer = Borongui::Creators::CreateFontRenderer();
    s_fontLoader = Borongui::Creators::CreateFontLoader();

	bool inited = false;

    #ifdef BGE_VULKAN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            s_backend = std::make_unique<Borongui::BoronGui_implVulkan>();
            inited = true;
            CreateInfo("Using BoronGui_implVulkan");
        }
    #endif

    #ifdef BGE_WIN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
            s_backend = std::make_unique<Borongui::BoronGui_implDX11>();
            inited = true;
            CreateInfo("Using BoronGui_implDX11");
        }
    #endif

	if (inited) {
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

void BoronGui::SubmitWidget(Borongui::TextFrame& p_textFrame) {
    if (!BGE_ASSERT_PTR(&p_textFrame, "TextFrame cannot be nullptr!")) {
        return;
    }

    p_textFrame.updatePosition();
    p_textFrame.getText().setZIndex(p_textFrame.getZIndex() + 1);

    s_widgets.push_back(&p_textFrame);
    s_widgets.push_back(&p_textFrame.getText());
}

void BoronGui::SubmitWidget(Borongui::InputFrame& p_inputFrame) {
    p_inputFrame.update();

    SubmitWidget(static_cast<Borongui::TextFrame&>(p_inputFrame));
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
		p_a.x() >= p_widget.getPosition().x() &&
		p_a.x() <= p_widget.getPosition().x() + p_widget.getSize().x() &&
		p_a.y() >= p_widget.getPosition().y() &&
		p_a.y() <= p_widget.getPosition().y() + p_widget.getSize().y()
	); //Ty google <:
}

void BoronGui::DrawWidgets() {
    static bool isDragging = false;
    static bool isUsing = false;
    static bool s_wasLeftDown = false;

    isUsing = false;
    isDragging = false;

    int biggestZindex = -1;
    for (Borongui::Widget* widget : s_widgets) {
        if (widget->getZIndex() > biggestZindex) {
            biggestZindex = widget->getZIndex();
        }
    }

    std::sort(s_widgets.begin(), s_widgets.end(),
        [](Borongui::Widget* a, Borongui::Widget* b) {
            if (a->getBringToFront() != b->getBringToFront()) {
                return !a->getBringToFront();
            }
            return a->getZIndex() < b->getZIndex();
        }
    );

    BML::Vec2 mousePos = Mouse::getMousePos();
    mousePos = BML::Vec2(mousePos.x(), screen_height - mousePos.y());

    const bool leftDown = Mouse::isLeftClicked();
    const bool justPressed = leftDown && !s_wasLeftDown;
    s_wasLeftDown = leftDown;

    if (justPressed) {
        Borongui::Widget* newFocus = nullptr;

        for (auto it = s_widgets.rbegin(); it != s_widgets.rend(); ++it) {
            Borongui::Widget* w = *it;
            if (w->isEnabled() && checkAABB(mousePos, *w)) {
                newFocus = w;
                break;
            }
        }

        for (Borongui::Widget* w : s_widgets) {
            w->setFocused(w == newFocus);
        }
    }

    for (auto it = s_widgets.rbegin(); it != s_widgets.rend(); ++it) { // input loop
        Borongui::Widget* widget = *it;

        widget->setClickEvent(false);

        if (!widget->isEnabled()) {
            widget->setFocused(false);
            continue;
        }

        widget->setHovered(false);

        if (checkAABB(mousePos, *widget) && !isUsing) {
            widget->setHovered(true);
            isUsing = true;

            if (leftDown) {
                const float border = 30.0f;

                float left = widget->getPosition().x();
                float right = left + widget->getSize().x();

                float top = widget->getPosition().y();
                float bottom = top + widget->getSize().y();

                bool onEdge = (mousePos.x() <= left + border) ||
                    (mousePos.x() >= right - border) ||
                    (mousePos.y() <= top + border) ||
                    (mousePos.y() >= bottom - border);

                if (onEdge) {
                    s_resizeWidgetEvent.fire();
                    std::cout << "in border" << std::endl;
                }

                widget->setClicked(true);

                std::chrono::milliseconds clickInterval(widget->getClickInterval());
                const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

                if (now - widget->getLastClickTime() >= clickInterval) {
                    widget->setLastClickTime(now);
                    widget->setClickEvent(true);
                } else {
                    widget->setClickEvent(false);
                }

                if (!isDragging && widget->canBeFocused()) {
                    isDragging = true;

                    widget->setPreviousZIndex(widget->getZIndex());
                    widget->setZIndex(biggestZindex + 1);
                    widget->setDragging(true);
                }
            } else {
                widget->setClicked(false);
            }
        } else {
            widget->setClicked(false);
        }


        if (widget->isDragging()) {
            bool stopDragging = !Mouse::isLeftClicked();

            if (stopDragging) {
                widget->setClicked(false);
            }

            if (widget->canDrag() && widget->canBeFocused()) {
                BML::Vec2 moveDist = BML::Vec2(Mouse::getDelta().x(), -Mouse::getDelta().y());

                widget->addPosition(moveDist, true);

                for (Borongui::Widget* child : widget->getChildren()) {
                    child->addPosition(moveDist);
                }
            }

            if (stopDragging) {
                widget->setZIndex(widget->getPreviousZIndex());
                widget->setDragging(false);
                isDragging = false;
            }
        }
    }

    std::sort(s_widgets.begin(), s_widgets.end(), //z-Index sorting
        [](Borongui::Widget* a, Borongui::Widget* b) {
            return a->getZIndex() < b->getZIndex();
        }
    );

    for (auto it = s_widgets.begin(); it != s_widgets.end(); ++it) { //rendering loop
        Borongui::Widget* widget = *it;

        if (!widget->isVisible() || !widget->isEnabled()) {
            continue;
        }

        Borongui::Text* text = dynamic_cast<Borongui::Text*>(widget);

        if (text) {
            for (auto& vertex : text->getTextLayout().getVertices()) {
                vertex.guiPos = { text->getPosition().x(), text->getPosition().y() };
            }

            Borongui::FontLoadingStruct fontLoadingStruct{};

            fontLoadingStruct.font = &text->getFont();

            if (!s_fontLoader->isLoaded()) {
                s_fontLoader->load(fontLoadingStruct);
            }

            Borongui::FontDrawingStruct fontDrawingStruct{};

            fontDrawingStruct.text = text;
            fontDrawingStruct.fontLoader = s_fontLoader.get();

            s_fontRenderer->UploadTextToBatch(fontDrawingStruct);

            continue;
        }

        uint32_t vertexOffset = static_cast<uint32_t>(s_vertices.size());

        GPUVector4 color = GPUVector4(widget->getColor().x() / 255.0f, widget->getColor().y() / 255.0f, widget->getColor().z() / 255.0f, widget->getColor().w());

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
            guiVertex.textureID = widget->getTextureID();
            guiVertex.uv = vertex.uv;

            s_vertices.push_back(guiVertex);
        }

        for (auto index : widget->getIndices()) {
            s_indicies.push_back(vertexOffset + index);
        }
    }
    
    s_backend->UploadBatch(s_vertices, s_indicies);
    s_backend->DrawBatch();
    
    s_fontRenderer->DrawBatch();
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

bool BoronGui::isFiredResizeWidgetEvent() {
    return s_resizeWidgetEvent.use();
}
