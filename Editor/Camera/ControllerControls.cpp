#include "ControllerControls.h"
#include "Misc/Controller/Controller.h"

void ControllerControls::update(Camera& p_camera, const float& p_deltatime) {
    BML::Vec3 gyro = ControllerEffects::getGyroVelocity();

    const float deadzone = 0.05f;
    const float sensitivity = 1.0f;

    auto filter = [&](float v) {
        return (std::abs(v) < deadzone) ? 0.0f : v;
    };

    BML::Vec4 rot = {
        filter(gyro.x()) * p_deltatime * sensitivity,
        filter(-gyro.y()) * p_deltatime * sensitivity,
        filter(gyro.z()) * p_deltatime * sensitivity,
        1.0f
    };

    p_camera.AdjustRotation(rot * 2.0f);
}