#include "Controller.h"
#include <iostream>
#include "Logger/Logger.h"

SDL_Gamepad* ControllerEffects::s_pad = nullptr;

static Uint16 PercentToRumble(int percent) {
    if (percent < 0) {
        percent = 0;
    }

    if (percent > 100) {
        percent = 100;
    }

    return static_cast<Uint16>((0xFFFF * percent) / 100);
}

bool ControllerEffects::Init() {
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5_PLAYER_LED, "1");

    if (!SDL_Init(SDL_INIT_GAMEPAD)) {
        std::cout << "SDL Error: " << SDL_GetError() << std::endl;
        return false;
    }

    openFirstGamepad();
    return true;
}


void ControllerEffects::Shutdown() {
    if (s_pad) {
        SDL_CloseGamepad(s_pad);
        s_pad = nullptr;
    }

    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

bool ControllerEffects::openFirstGamepad() {
    if (s_pad && SDL_GamepadConnected(s_pad)) return true;

    if (s_pad) {
        SDL_CloseGamepad(s_pad);
        s_pad = nullptr;
    }

    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);

    if (ids && count > 0) {
        s_pad = SDL_OpenGamepad(ids[0]);
    }
    SDL_free(ids);

    if (s_pad) {
        if (SDL_GamepadHasSensor(s_pad, SDL_SENSOR_GYRO)) {
            if (!SDL_SetGamepadSensorEnabled(s_pad, SDL_SENSOR_GYRO, true)) {
                CreateError(std::string("Could not enable gyro: ") + SDL_GetError());
            }
        }
        else {
            CreateError("Gamepad doesnt have gyro");
        }
    }

    return s_pad != nullptr;
}

void ControllerEffects::Update() {
    SDL_UpdateGamepads();
}


void ControllerEffects::RumbleEffect(Uint32 p_duration, int p_strength) {
    if (!openFirstGamepad()) {
        return;
    }

    const Uint16 rumble = PercentToRumble(p_strength);
    SDL_RumbleGamepad(s_pad, rumble, rumble, p_duration);
}

void ControllerEffects::SetLEDColor(Uint8 r, Uint8 g, Uint8 b) {
    if (!openFirstGamepad()) {
        return;
    }

    if (!SDL_SetGamepadLED(s_pad, r, g, b)) {
        SDL_Log("Failed to set LED: %s", SDL_GetError());
    }
}

BML::Vec3 ControllerEffects::getGyroVelocity() {
    if (!s_pad) {
        return { 0, 0, 0 };
    }

    float data[3] = { 0, 0, 0 };
    if (!SDL_GetGamepadSensorData(s_pad, SDL_SENSOR_GYRO, data, 3)) {
        return { 0, 0, 0 };
    }
    return { data[0], data[1], data[2] };
}

SDL_Gamepad* ControllerEffects::getGamePad() {
    return s_pad;
}
