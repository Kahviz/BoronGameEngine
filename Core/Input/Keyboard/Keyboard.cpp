#include "Keyboard.h"
#include "Logger/Logger.h"

void keyCallback(GLFWwindow* p_window, int p_key, int p_scancode, int p_action, int p_mods) {
    if (p_action == GLFW_PRESS) {
        Keyboard::s_lastKey = static_cast<BoronCore::Keys>(p_key);
        Keyboard::s_lastKeyOnce = static_cast<BoronCore::Keys>(p_key);
    }
}

void Keyboard::Init(GLFWwindow* window) {
    if (!s_inited) {
        glfwSetKeyCallback(window, keyCallback);
        s_window = window;

        s_inited = true;
    }
}

bool Keyboard::isHeld(BoronCore::Keys key) {
    if (!s_inited) {
        CreateError("Keyboard class not initiliazed!");
        return false; 
    }

    return glfwGetKey(s_window, static_cast<int>(key)) == GLFW_PRESS;
}

BoronCore::Keys Keyboard::getLastPressedKey() {
    if (!s_inited) {
        CreateError("Keyboard class not initiliazed!");
        return {};
    }

    return s_lastKey;
}

BoronCore::Keys Keyboard::getLastPressedKeyOnce() {
    if (!s_inited) {
        CreateError("Keyboard class not initiliazed!");
        return {};
    }

    BoronCore::Keys key = s_lastKeyOnce;

    s_lastKeyOnce = BoronCore::Keys::None;

    return key;
}

const char* Keyboard::KeyToString(BoronCore::Keys key) {
    switch (key) {
        case BoronCore::Keys::A: return "A";
        case BoronCore::Keys::B: return "B";
        case BoronCore::Keys::C: return "C";
        case BoronCore::Keys::D: return "D";
        case BoronCore::Keys::E: return "E";
        case BoronCore::Keys::F: return "F";
        case BoronCore::Keys::G: return "G";
        case BoronCore::Keys::H: return "H";
        case BoronCore::Keys::I: return "I";
        case BoronCore::Keys::J: return "J";
        case BoronCore::Keys::K: return "K";
        case BoronCore::Keys::L: return "L";
        case BoronCore::Keys::M: return "M";
        case BoronCore::Keys::N: return "N";
        case BoronCore::Keys::O: return "O";
        case BoronCore::Keys::P: return "P";
        case BoronCore::Keys::Q: return "Q";
        case BoronCore::Keys::R: return "R";
        case BoronCore::Keys::S: return "S";
        case BoronCore::Keys::T: return "T";
        case BoronCore::Keys::U: return "U";
        case BoronCore::Keys::V: return "V";
        case BoronCore::Keys::W: return "W";
        case BoronCore::Keys::X: return "X";
        case BoronCore::Keys::Y: return "Y";
        case BoronCore::Keys::Z: return "Z";
        case BoronCore::Keys::One: return "1";
        case BoronCore::Keys::Two: return "2";
        case BoronCore::Keys::Three: return "3";
        case BoronCore::Keys::Four: return "4";
        case BoronCore::Keys::Five: return "5";
        case BoronCore::Keys::Six: return "6";
        case BoronCore::Keys::Seven: return "7";
        case BoronCore::Keys::Eight: return "8";
        case BoronCore::Keys::Nine: return "9";
        case BoronCore::Keys::Space: return " ";
        
        default: return "";
    }
}
