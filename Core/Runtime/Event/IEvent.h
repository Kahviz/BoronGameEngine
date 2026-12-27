#pragma once

#include <string>

#include "Enums.h"

namespace BoronCore {
class IEvent {
public:
	virtual ~IEvent() = default;

	void setEventType(const BoronCore::Enums::EventType& p_eventType);

	const std::string& getName() const;
	const BoronCore::Enums::EventType& getEventType() const;
	bool hasEventType() const;
protected:
	std::string m_name{};
	BoronCore::Enums::EventType m_eventType = BoronCore::Enums::EventType::None;
};
}