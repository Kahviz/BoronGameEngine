#pragma once

#include "GLOBALS.h"
#include "Widgets/Frame.h"

#include "Structs/PerFrameStruct.h"
#include "Structs/BoronGuiNeedsStruct.h"

namespace BoronGuiBackends {
	class IBackend {
	public:
		virtual ~IBackend() = default;

		virtual void Init() = 0;
		virtual void Destroy() = 0;

		virtual void ReSizeViewport(GPUVector2 p_newSize) = 0;
		virtual void UpdatePerFrameOBJ(Borongui::PerFrameStruct& p_perFrameStuct) = 0;
		virtual void UploadBatch(const std::vector<Vertex2d>& p_vertices, const std::vector<uint32_t>& p_indices) = 0;
		virtual void DrawBatch() = 0;

		virtual void SetBoronGuiNeeds(Borongui::BoronGuiNeedsStruct& p_boronGuiNeeds) = 0;

		virtual Borongui::BoronGuiNeedsStruct& getBoronGuiNeeds() = 0;
	};
};