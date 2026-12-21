#pragma once

#include "Text.h"
#include "Frame.h"

namespace Borongui {
class TextFrame : public Borongui::Frame {
public:
	void updatePosition();

	Borongui::Text& getText();
	const Borongui::Text& getText() const;
private:
	Borongui::Text m_text{};
};
}