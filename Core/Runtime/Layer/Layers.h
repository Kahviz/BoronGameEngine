#pragma once

#include <vector>
#include <memory>

#include "ILayer.h"

namespace BoronCore {
class Layers {
public:
	void pushLayer(std::unique_ptr<ILayer>& p_layer);
	const std::vector<std::unique_ptr<ILayer>>& getLayers() const;
private:
	std::vector<std::unique_ptr<ILayer>> m_layers{};
};
}