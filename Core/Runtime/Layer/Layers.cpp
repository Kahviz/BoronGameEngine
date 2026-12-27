#include "Layers.h"

void BoronCore::Layers::pushLayer(std::unique_ptr<ILayer>& p_layer) {
	p_layer->onAttach();
	m_layers.push_back(p_layer);
}

const std::vector<std::unique_ptr<ILayer>>& BoronCore::Layers::getLayers() const {
	return m_layers;
}
