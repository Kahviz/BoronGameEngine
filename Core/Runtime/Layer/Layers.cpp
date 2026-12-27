#include "Layers.h"

void BoronCore::Layers::pushLayer(std::unique_ptr<ILayer>& p_layer) {
	p_layer->onAttach();
	m_layers.push_back(p_layer);
}

void BoronCore::Layers::popLayer(const std::unique_ptr<ILayer>& p_layer) {
	std::vector<std::unique_ptr<ILayer>>::iterator it = std::find(m_layers.begin(), m_layers.end(), p_layer);

	if (it != m_layers.end()) {
		it->get()->onDetach();
		m_layers.erase(it);
	}
}

void BoronCore::Layers::updateLayers(const float& p_deltatime) {
	for (const std::unique_ptr<ILayer>& layer : m_layers) {
		layer->onUpdate(p_deltatime);
	}
}

[[nodiscard]]
const std::vector<std::unique_ptr<ILayer>>& BoronCore::Layers::getLayers() const {
	return m_layers;
}
