#include "CameraControl.h"

#include "GLOBALS.h"

#include <string>

#include <GLFW/glfw3.h>

#include "Keyboard/Keyboard.h"
#include "Mouse/Mouse.h"

#include "IRenderer.h"

void CameraControl::MakeCameraControls(Window& wnd, float deltaTime) {
    float speed = 5.0f * deltaTime;
    float sensitivity = 0.002f;

    Camera& cam = wnd.getGraphics()->getCamera();
    BML::Vector3 forward = cam.getForward();
    BML::Vector3 right = cam.getRight();

    GLFWwindow* glfwWND = wnd.getWindow();

    if (Keyboard::isHeld(glfwWND, Boron::Keys::LeftShift)) {
        speed = 100.0f * deltaTime;
    }

    if (Keyboard::isHeld(glfwWND, Boron::Keys::A)) {
        cam.AdjustPosition(-right.x() * speed, -right.y() * speed, -right.z() * speed);
    }
    
    if (Keyboard::isHeld(glfwWND, Boron::Keys::D)) {
        cam.AdjustPosition(right.x() * speed, right.y() * speed, right.z() * speed);
    }
        
    if (Keyboard::isHeld(glfwWND, Boron::Keys::S)) {
        cam.AdjustPosition(-forward.x() * speed, -forward.y() * speed, -forward.z() * speed);
    }

    if (Keyboard::isHeld(glfwWND, Boron::Keys::W)) {
        cam.AdjustPosition(forward.x() * speed, forward.y() * speed, forward.z() * speed);
    }

    if (Keyboard::isHeld(glfwWND, Boron::Keys::Q)) {
        cam.AdjustPosition(0.0f, -speed, 0.0f);
    }
    
    if (Keyboard::isHeld(glfwWND, Boron::Keys::E)) {
        cam.AdjustPosition(0.0f, speed, 0.0f);
    }
        

    if (glfwGetMouseButton(glfwWND, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
        float x = -Mouse::getDeltaY() * sensitivity;
        float y = Mouse::getDeltaX() * sensitivity;

        cam.SetRotationX(std::clamp(cam.getRotationVector().x() + x, DegreesToRadians(-89.9f), DegreesToRadians(89.9f)));
        cam.AdjustRotation(0.0f, y, 0.0f);
    }

}

BML::Matrix4x4 CameraControl::GetViewMatrix(const Camera& cam) {
    return cam.getViewMatrix();
}

BML::Matrix4x4 CameraControl::GetProjectionMatrix(const Camera& cam, float aspectRatio) {
    return cam.getProjectionMatrix();
}