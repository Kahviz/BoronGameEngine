#include "IEvent.h"

void BoronCore::IEvent::fire(const bool& p_fired) {
	m_fired = p_fired;
}

void BoronCore::IEvent::setEventType(const BoronCore::Enums::EventType& p_eventType) {
	m_eventType = p_eventType;
}

bool BoronCore::IEvent::use() {
	if (m_fired) [[unlikely]] {
		m_fired = false;
		return true;
	}

	return false;
}

[[nodiscard]]
const std::string& BoronCore::IEvent::getName() const {
	return m_name;
}

[[nodiscard]]
const BoronCore::Enums::EventType& BoronCore::IEvent::getEventType() const {
	return m_eventType;
}

const bool& BoronCore::IEvent::isFired() const {
	return m_fired;
}

[[nodiscard]]
bool BoronCore::IEvent::hasEventType() const {
	bool hasEventType = m_eventType != BoronCore::Enums::EventType::None;

	return hasEventType;
}