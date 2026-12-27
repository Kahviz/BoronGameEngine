#pragma once

#include <GLFW/glfw3.h>
#include "Camera/Camera.h"
#include "Window/Window.h"

class CameraControl
{
public:
	static void MakeCameraControls(Window& wnd, const float& p_deltaTime);
	static BML::Matrix4x4 GetViewMatrix(const Camera& cam);
	static BML::Matrix4x4 GetProjectionMatrix(const Camera& cam, float aspectRatio);
};