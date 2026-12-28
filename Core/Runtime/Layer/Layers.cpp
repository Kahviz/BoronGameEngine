#include "Layers.h"

void BoronCore::Layers::pushLayer(BoronCore::ILayer& p_layer) {
	p_layer.onAttach();
	m_layers.emplace_back(std::move(p_layer));
}

void BoronCore::Layers::popLayer(const BoronCore::ILayer& p_layer) {
	std::vector<BoronCore::ILayer>::iterator it = std::find(m_layers.begin(), m_layers.end(), p_layer);

	if (it != m_layers.end()) {
		it->onDetach();
		m_layers.erase(it);
	}
}

void BoronCore::Layers::updateLayers(const float& p_deltatime) {
	for (BoronCore::ILayer& layer : m_layers) {
		layer.onUpdate(p_deltatime);
	}
}

[[nodiscard]]
const std::vector<BoronCore::ILayer>& BoronCore::Layers::getLayers() const {
	return m_layers;
}

[[nodiscard]]
std::vector<BoronCore::ILayer>& BoronCore::Layers::getLayers() {
	return m_layers;
}
