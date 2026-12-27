#pragma once

#include <vector>
#include <string>
#include "Enums.h"

struct ConsoleLine {
	std::string text = "NULL";
	std::string timestamp = "NULL";

	BoronCore::Enums::Editor::ConsoleLineType type = BoronCore::Enums::Editor::ConsoleLineType::Info;
};

class Console {
public:
	void write(std::string text, const BoronCore::Enums::Editor::ConsoleLineType& p_type);
	void update();
	void setMaxConsoleSize(const int& p_maxConsoleSize);

	const std::vector<ConsoleLine>& getConsoleLog();
	bool isWrited();
private:
	std::vector<ConsoleLine> m_consoleLog;

	int m_maxConsoleSize = 100;
	bool m_writed = false;
};