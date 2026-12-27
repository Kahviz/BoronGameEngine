#include "ILayer.h"

void ILayer::setEnabled(const bool& p_enabled) {
	m_enabled = p_enabled;
}

bool ILayer::isEnabled() const {
	return m_enabled;
}
