#pragma once

#include <vector>
#include <string>
#include "Enums.h"

struct ConsoleLine {
	std::string text = "NULL";
	std::string timestamp = "NULL";

	BoronCore::Enums::ConsoleLineType type = BoronCore::Enums::ConsoleLineType::Info;
};

class Console {
public:
	void Write(std::string text, BoronCore::Enums::ConsoleLineType p_type);
	void Update();
	void setMaxConsoleSize(const int& p_maxConsoleSize);

	const std::vector<ConsoleLine>& getConsoleLog();
	bool isWrited();
private:
	std::vector<ConsoleLine> m_consoleLog;

	int m_maxConsoleSize = 100;
	bool m_writed = false;
};