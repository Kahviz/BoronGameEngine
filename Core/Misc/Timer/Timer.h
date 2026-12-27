#pragma once

#include <chrono>

namespace BoronCore {
class Timer {
public:
	//p_time is in millisecunds
	Timer(const std::chrono::milliseconds p_time);
	void update();
	void reset();
	
	const bool& isFired() const;
	bool useFired();
private:
	std::chrono::steady_clock::time_point m_start{};
	std::chrono::milliseconds m_time{};
	bool m_fire = false;
};
}