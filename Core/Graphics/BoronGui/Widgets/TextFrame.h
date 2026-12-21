#pragma once

#include "Text.h"
#include "Frame.h"

namespace Borongui {
class TextFrame : public Borongui::Frame {
public:
	void updatePositions();
	Borongui::Text& getText();
	const Borongui::Text& getText() const;
private:
	Borongui::Text m_text{};
};
}