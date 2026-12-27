#include "IEvent.h"

void BoronCore::IEvent::setEventType(const BoronCore::Enums::EventType& p_eventType) {
	m_eventType = p_eventType;
}

[[nodiscard]]
const std::string& BoronCore::IEvent::getName() const {
	return m_name;
}

[[nodiscard]]
const BoronCore::Enums::EventType& BoronCore::IEvent::getEventType() const {
	return m_eventType;
}
