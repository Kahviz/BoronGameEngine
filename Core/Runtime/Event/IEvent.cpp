#include "IEvent.h"

[[nodiscard]]
const std::string& BoronCore::IEvent::getName() const {
	return m_name;
}

[[nodiscard]]
const BoronCore::EventType& BoronCore::IEvent::getEventType() const {
	return m_eventType;
}
