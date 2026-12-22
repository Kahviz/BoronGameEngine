#include "Timer.h"

Timer::Timer(const std::chrono::milliseconds p_time) {
	m_time = p_time;
	m_start = std::chrono::high_resolution_clock::now();
}

void Timer::update() {
	std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

	if (now - m_start >= m_time) {
		m_fire = true;
	}
}