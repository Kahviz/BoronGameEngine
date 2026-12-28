#pragma once

#include <string>

#include "Enums.h"

namespace BoronCore {
class IEvent {
public:
	virtual ~IEvent() = default;

	//override p_fired if you want to cancel the firing
	void fire(const bool& p_fired = true);
	void setEventType(const BoronCore::Enums::EventType& p_eventType);
	void use();

	const std::string& getName() const;
	const BoronCore::Enums::EventType& getEventType() const;
	const bool& isFired() const;
	bool hasEventType() const;
protected:
	std::string m_name{};
	bool m_fired = false;

	BoronCore::Enums::EventType m_eventType = BoronCore::Enums::EventType::None;
};
}