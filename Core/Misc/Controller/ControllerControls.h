#pragma once

#include "Camera/Camera.h"

class ControllerControls {
public:
	static void update(Camera& p_camera, const float& p_deltatime);
};