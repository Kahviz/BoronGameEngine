#pragma once

#include <string>

namespace BoronCore {
class IEvent {
public:
	virtual ~IEvent() = default;

	const std::string& getName() const;
protected:
	std::string m_name{};
};
}