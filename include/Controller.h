#pragma once
#include "SDL3/SDL.h"
#include "BoronMathLibrary.h"

class ControllerEffects {
public:
    ControllerEffects() = delete;

    static bool Init();
    static void Shutdown();

    static void RumbleEffect(Uint32 p_duration, int p_strength);
    static void SetLEDColor(Uint8 r, Uint8 g, Uint8 b);
    static void Update();
    static BML::Vec3 getGyroVelocity();
    static SDL_Gamepad* getGamePad();
private:
    static bool openFirstGamepad();
    static SDL_Gamepad* s_pad;
};