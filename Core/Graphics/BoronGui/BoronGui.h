#pragma once

#include <vector>

#include "Multiplatform/BoronPlatform.h"

#include "Widgets/Widgets.h"
#include "Widgets/Widget.h"

#include "Backends/IBackend.h"

#ifdef BGE_WIN
#include "Backends/BoronGui_implDX11.h"
#endif

#ifdef BGE_VULKAN
#include "Backends/BoronGui_implVulkan.h"
#endif

#include "Layout/VerticalLayout.h"
#include "Layout/HorizontalLayout.h"

#include "Font/IFontLoader.h"
#include "IFontRenderer.h"

#include "Structs/PerFrameStruct.h"
#include "Structs/BoronGuiNeedsStruct.h"
#include "Widgets/TextFrame.h"
#include "Widgets/InputFrame.h"

#include "Runtime/Event/IEvent.h"

class BoronGui {
public:
	static void InitBoronGui(Borongui::BoronGuiNeedsStruct& p_boronGuiNeeds);
	static void Destroy();

	static void UpdatePerFrameOBJ(Borongui::PerFrameStruct& p_perFrameStuct);
	static void EndFrame();
	static void ReSizeViewport(GPUVector2 p_newSize);
	static void DrawWidgets();

	static void SubmitWidget(Borongui::Widget& p_widget);
	static void SubmitWidget(Borongui::TextFrame& p_textFrame);
	static void SubmitWidget(Borongui::InputFrame& p_inputFrame);

	static std::unique_ptr<BoronGuiBackends::IBackend>& getBackend();
	static const std::vector<Borongui::Widget*>& getWidgets();

	static const bool& isInited();

	static bool isFiredResizeWidgetEvent();
private:
	static std::unique_ptr<BoronGuiBackends::IBackend> s_backend;

	static std::vector<Vertex2d> s_vertices;
	static std::vector<uint32_t> s_indicies;

	static std::vector<Borongui::Widget*> s_widgets;
	static bool s_inited;

	static std::unique_ptr<Borongui::IFontRenderer> s_fontRenderer;

	static std::unique_ptr<Borongui::IFontLoader> s_fontLoader;
	static Borongui::Font s_font;
	static std::vector<Borongui::FontDrawingStruct> s_texts;

	static BoronCore::IEvent s_resizeWidgetEvent;
};