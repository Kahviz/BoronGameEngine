#include "Frame.h"
#include "BoronGui.h"
#include "GLOBALS.h"

Borongui::Frame::Frame() {
	setRounding(Borongui::frameRounding);
	setColor(Borongui::frameColor);
	setClickColor(Borongui::frameClickColor);
	setHoverColor(Borongui::frameHoverColor);
}

void Borongui::Frame::updateSettings() {
	setRounding(Borongui::frameRounding);
}
