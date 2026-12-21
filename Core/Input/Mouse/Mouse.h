#pragma once
#include "BoronMathLibrary.h"
#include "GLOBALS.h"
#include "Logger/Logger.h"
#include "Window/Window.h"

class Mouse {
public:
	Mouse() {
		CreateInfo("Mouse created");
	}

	static void updateMouse(Window* window);
	static void resetMouseButtons();
	static const BML::Vec2& getMousePos();
	static const float& getMousePosX();
	static const float& getMousePosY();

	static const BML::Vec2& getMousePosFromBottom();

	static const float& getMousePosYFromBottom();

	static const BML::Vec2& getDelta();
	static const float& getDeltaX();
	static const float& getDeltaY();
	static const bool& isLeftClicked();
	static const bool& isRightClicked();
private:
	static BML::Vec2 m_lastMousePos;
	static BML::Vec2 m_mousePos;
	static bool m_firstmouse;
	static bool m_leftClicked;
	static bool m_rightClicked;
	static bool m_middleClicked;
};