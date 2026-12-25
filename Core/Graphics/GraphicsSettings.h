#pragma once
#include <cstdint>

#include "Frustrum/Frustrum.h"

inline uint32_t SHADOW_MAP_SIZE = 4026;
inline int SHADOW_MAP_UPDATE_INTERVAL = 2;

inline float ZNEAR = 0.01f;
inline float ZFAR = 1000.0f;

inline float FOVY = 90.0f * PI / 180.0f;
inline float FOV = 90.0f;

inline Frustum FRUSTRUM = {};