#pragma once

#include <vector>
#include <memory>

#include "ILayer.h"

namespace BoronCore {
class Layers {
public:
	void pushLayer(BoronCore::ILayer& p_layer);
	void popLayer(const BoronCore::ILayer& p_layer);
	void updateLayers(const float& p_deltatime);

	const std::vector<BoronCore::ILayer>& getLayers() const;
	std::vector<BoronCore::ILayer>& getLayers();
private:
	std::vector<BoronCore::ILayer> m_layers{};
};
}