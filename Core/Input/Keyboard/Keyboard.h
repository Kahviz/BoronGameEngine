#pragma once
#include "GLOBALS.h"
#include "Enums.h"
#include <unordered_map>

class Keyboard
{
public:
    static void Init(GLFWwindow* window);
    static bool isHeld(BoronCore::Keys key);

    static BoronCore::Keys getLastPressedKey();
    static BoronCore::Keys getLastPressedKeyOnce();

    inline static BoronCore::Keys s_lastKey = static_cast<BoronCore::Keys>(0);
    inline static BoronCore::Keys s_lastKeyOnce = static_cast<BoronCore::Keys>(0);

    static const char* KeyToString(BoronCore::Keys key);
private:
    inline static bool s_inited = false;
    inline static GLFWwindow* s_window{};
};