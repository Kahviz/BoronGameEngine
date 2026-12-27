#include "ILayer.h"

void BoronCore::ILayer::setEnabled(const bool& p_enabled) {
	m_enabled = p_enabled;
}

bool BoronCore::ILayer::isEnabled() const {
	return m_enabled;
}
