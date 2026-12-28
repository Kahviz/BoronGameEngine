#include "Layers.h"

#include <algorithm>

void BoronCore::Layers::pushLayer(std::unique_ptr<BoronCore::ILayer> p_layer) {
    p_layer->onAttach();
    m_layers.emplace_back(std::move(p_layer));
}

void BoronCore::Layers::popLayer(BoronCore::ILayer* p_layer) {
    auto iterator = std::find_if(m_layers.begin(), m_layers.end(),
        [p_layer](const std::unique_ptr<BoronCore::ILayer>& layer) {
            return layer.get() == p_layer;
        });

    if (iterator != m_layers.end()) {
        (*iterator)->onDetach();
        m_layers.erase(iterator);
    }
}

void BoronCore::Layers::updateLayers(const float& p_deltatime) {
	for (std::unique_ptr<BoronCore::ILayer>& layer : m_layers) {
		layer->onUpdate(p_deltatime);
	}
}

[[nodiscard]]
const std::vector<std::unique_ptr<BoronCore::ILayer>>& BoronCore::Layers::getLayers() const {
    return m_layers;
}

[[nodiscard]]
std::vector<std::unique_ptr<BoronCore::ILayer>>& BoronCore::Layers::getLayers() {
    return m_layers;
}