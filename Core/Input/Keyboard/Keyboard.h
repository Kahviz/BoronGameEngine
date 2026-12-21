#pragma once
#include "GLOBALS.h"
#include "Enums.h"
#include <unordered_map>

class Keyboard
{
public:
    static void Init(GLFWwindow* window);
    static bool isHeld(Boron::Keys key);

    static Boron::Keys getLastPressedKey();
    static Boron::Keys getLastPressedKeyOnce();

    inline static Boron::Keys s_lastKey = static_cast<Boron::Keys>(0);
    inline static Boron::Keys s_lastKeyOnce = static_cast<Boron::Keys>(0);

    static const char* KeyToString(Boron::Keys key);
private:
    inline static bool s_inited = false;
    inline static GLFWwindow* s_window{};
};