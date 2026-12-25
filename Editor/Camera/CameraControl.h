#pragma once

#include <GLFW/glfw3.h>
#include "Camera/Camera.h"
#include "Window/Window.h"

class CameraControl
{
public:
	void MakeCameraControls(Window& wnd, const float& p_deltaTime);
	BML::Matrix4x4 GetViewMatrix(const Camera& cam);
	BML::Matrix4x4 GetProjectionMatrix(const Camera& cam, float aspectRatio);
};