#pragma once

#include <vector>
#include <memory>

#include "ILayer.h"

namespace BoronCore {
class Layers {
public:
	void pushLayer(std::unique_ptr<BoronCore::ILayer> p_layer);
	void popLayer(BoronCore::ILayer* p_layer);

	void updateLayers(const float& p_deltatime);

	const std::vector<std::unique_ptr<BoronCore::ILayer>>& getLayers() const;
	std::vector<std::unique_ptr<BoronCore::ILayer>>& getLayers();
private:
	std::vector<std::unique_ptr<BoronCore::ILayer>> m_layers{};
};
}