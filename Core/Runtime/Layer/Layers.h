#pragma once

#include <vector>
#include <memory>

#include "ILayer.h"

namespace BoronCore {
class Layers {
public:
	void pushLayer(std::unique_ptr<ILayer>& p_layer);
	void popLayer(const std::unique_ptr<ILayer>& p_layer);
	void updateLayers(const float& p_deltatime);

	const std::vector<std::unique_ptr<ILayer>>& getLayers() const;
private:
	std::vector<std::unique_ptr<ILayer>> m_layers{};
};
}