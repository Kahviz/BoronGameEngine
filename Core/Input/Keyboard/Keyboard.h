#pragma once
#include "GLOBALS.h"
#include "Enums.h"
#include <unordered_map>

class Keyboard
{
public:
    static void Init(GLFWwindow* p_window);
    static const bool& isHeld(const BoronCore::Enums::Keys& p_key);

    static const BoronCore::Enums::Keys& getLastPressedKey();
    static const BoronCore::Enums::Keys& getLastPressedKeyOnce();

    inline static BoronCore::Enums::Keys s_lastKey = static_cast<BoronCore::Enums::Keys>(0);
    inline static BoronCore::Enums::Keys s_lastKeyOnce = static_cast<BoronCore::Enums::Keys>(0);

    static const char* KeyToString(BoronCore::Enums::Keys key);
private:
    inline static bool s_inited = false;
    inline static GLFWwindow* s_window{};
};