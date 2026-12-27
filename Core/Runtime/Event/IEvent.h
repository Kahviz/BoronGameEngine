#pragma once

#include <string>

#include "Enums.h"

namespace BoronCore {
class IEvent {
public:
	virtual ~IEvent() = default;

	const std::string& getName() const;
	const BoronCore::EventType& getEventType() const;
protected:
	std::string m_name{};
	BoronCore::EventType m_eventType{};
};
}