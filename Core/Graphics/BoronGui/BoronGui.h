#pragma once

#include <vector>

#include "Multiplatform/BoronPlatform.h"

#include "Widgets/Widgets.h"
#include "Widgets/Widget.h"

#include "Backends/Backends.h"
#include "Backends/BoronGui_implVulkan.h"

#ifdef BGE_WIN
#include "Backends/BoronGui_implDX11.h"
#endif

#include "BoronGuiTypes.h"

#include "Layout/VerticalLayout.h"
#include "Layout/HorizontalLayout.h"

#include "Font/IFontLoader.h"

class BoronGui {
public:
	static void UpdatePerFrameOBJ(Borongui::PerFrameStuct& p_perFrameStuct);
	static void InitBoronGui(Borongui::BoronGuiNeeds& p_boronGuiNeeds);
	static void SubmitWidget(Borongui::Widget& p_widget);
	static void EndFrame();
	static void Destroy();
	static void ReSizeViewport(GPUVector2 p_newSize);
	static void DrawWidgets();
private:
	static std::unique_ptr<BoronGuiBackends::Backends> m_backend;

	static std::vector<Vertex2d> m_vertices;
	static std::vector<uint32_t> m_indicies;

	static std::vector<Borongui::Widget*> widgets;
	static bool m_inited;
};