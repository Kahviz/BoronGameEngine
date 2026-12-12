#pragma once

#include "GLOBALS.h"
#include "BoronGuiTypes.h"
#include "Widgets/Frame.h"

#include "Structs/PerFrameStruct.h"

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

		virtual void SetBoronGuiNeeds(Borongui::BoronGuiNeeds& p_boronGuiNeeds) = 0;

		virtual Borongui::BoronGuiNeeds& getBoronGuiNeeds() = 0;
	};
};