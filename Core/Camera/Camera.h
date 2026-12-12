#pragma once
#include "BoronMathLibrary.h"

class Camera
{
public:
    Camera();
    Camera& operator=(const Camera&) = delete;

    void SetProjectionValues(float fovDegrees, float aspectRatio, float nearZ, float farZ);

    const BML::Matrix4x4& getViewMatrix() const;
    const BML::Matrix4x4& getProjectionMatrix() const;

    const BML::Vector4& getPositionVector() const;
    const BML::Vector3& getPositionVector3() const;
    const BML::Vector4& getRotationVector() const;
    const BML::Vector3& getRotationVector3() const;

    void SetPosition(const BML::Vector4& pos);
    void SetPosition(float x, float y, float z);
    void AdjustPosition(const BML::Vector4& pos);
    void AdjustPosition(float x, float y, float z);
    void SetRotation(const BML::Vector4& rot);
    void SetRotation(float x, float y, float z);
    void SetRotationX(float x);
    void SetRotationY(float y);
    void SetRotationZ(float z);
    void AdjustRotation(const BML::Vector4& rot);
    void AdjustRotation(float x, float y, float z);

    BML::Vector3 getForward() const;
    BML::Vector3 getRight() const;
    BML::Vector3 getUp() const;
    void UpdateViewMatrix();

private:
    BML::Vector4 posVector;
    BML::Vector4 rotVector;
    BML::Vector3 pos;
    BML::Vector3 rot;
    BML::Matrix4x4 viewMatrix;
    BML::Matrix4x4 projectionMatrix;

    const BML::Vector3 DEFAULT_RIGHT_VECTOR = { 1.0f, 0.0f, 0.0f };
    const BML::Vector3 DEFAULT_FORWARD_VECTOR = { 0.0f, 0.0f, 1.0f };
    const BML::Vector3 DEFAULT_UP_VECTOR = { 0.0f, 1.0f, 0.0f };
};