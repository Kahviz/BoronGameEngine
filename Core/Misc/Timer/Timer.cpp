#include "Timer.h"

BoronCore::Timer::Timer(const std::chrono::milliseconds p_time) {
	m_time = p_time;
	m_start = std::chrono::high_resolution_clock::now();
}

void BoronCore::Timer::update() {
	m_fire = false;
	std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

	if (now - m_start >= m_time) {
		m_fire = true;
		m_start += m_time;
	}
}

const bool& BoronCore::Timer::isFired() const {
	return m_fire;
}

bool BoronCore::Timer::useFired() {
	bool fire = m_fire;
	m_fire = false;
	return fire;
}

void BoronCore::Timer::reset() {
	m_start = std::chrono::steady_clock::now();
	m_fire = false;
}