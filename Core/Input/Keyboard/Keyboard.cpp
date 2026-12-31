#include "Keyboard.h"
#include "Logger/Logger.h"

void keyCallback(GLFWwindow* p_window, int p_key, int p_scancode, int p_action, int p_mods) {
    if (p_action == GLFW_PRESS) {
        Keyboard::s_lastKey = static_cast<BoronCore::Enums::Keys>(p_key);
        Keyboard::s_lastKeyOnce = static_cast<BoronCore::Enums::Keys>(p_key);
    }
}

void Keyboard::Init(GLFWwindow* p_window) {
    if (!s_inited) {
        glfwSetKeyCallback(p_window, keyCallback);
        s_window = p_window;

        s_inited = true;
    }
}

const bool& Keyboard::isHeld(const BoronCore::Enums::Keys& p_key) {
    if (!s_inited) {
        CreateError("Keyboard class not initiliazed!");
        return false; 
    }

    return glfwGetKey(s_window, static_cast<int>(p_key)) == GLFW_PRESS;
}

const BoronCore::Enums::Keys& Keyboard::getLastPressedKey() {
    if (!s_inited) {
        CreateError("Keyboard class not initiliazed!");
        return {};
    }

    return s_lastKey;
}

const BoronCore::Enums::Keys& Keyboard::getLastPressedKeyOnce() {
    if (!s_inited) {
        CreateError("Keyboard class not initiliazed!");
        return {};
    }

    BoronCore::Enums::Keys key = s_lastKeyOnce;

    s_lastKeyOnce = BoronCore::Enums::Keys::None;

    return key;
}

const char* Keyboard::KeyToString(BoronCore::Enums::Keys key) {
    switch (key) {
        case BoronCore::Enums::Keys::A: return "A";
        case BoronCore::Enums::Keys::B: return "B";
        case BoronCore::Enums::Keys::C: return "C";
        case BoronCore::Enums::Keys::D: return "D";
        case BoronCore::Enums::Keys::E: return "E";
        case BoronCore::Enums::Keys::F: return "F";
        case BoronCore::Enums::Keys::G: return "G";
        case BoronCore::Enums::Keys::H: return "H";
        case BoronCore::Enums::Keys::I: return "I";
        case BoronCore::Enums::Keys::J: return "J";
        case BoronCore::Enums::Keys::K: return "K";
        case BoronCore::Enums::Keys::L: return "L";
        case BoronCore::Enums::Keys::M: return "M";
        case BoronCore::Enums::Keys::N: return "N";
        case BoronCore::Enums::Keys::O: return "O";
        case BoronCore::Enums::Keys::P: return "P";
        case BoronCore::Enums::Keys::Q: return "Q";
        case BoronCore::Enums::Keys::R: return "R";
        case BoronCore::Enums::Keys::S: return "S";
        case BoronCore::Enums::Keys::T: return "T";
        case BoronCore::Enums::Keys::U: return "U";
        case BoronCore::Enums::Keys::V: return "V";
        case BoronCore::Enums::Keys::W: return "W";
        case BoronCore::Enums::Keys::X: return "X";
        case BoronCore::Enums::Keys::Y: return "Y";
        case BoronCore::Enums::Keys::Z: return "Z";
        case BoronCore::Enums::Keys::One: return "1";
        case BoronCore::Enums::Keys::Two: return "2";
        case BoronCore::Enums::Keys::Three: return "3";
        case BoronCore::Enums::Keys::Four: return "4";
        case BoronCore::Enums::Keys::Five: return "5";
        case BoronCore::Enums::Keys::Six: return "6";
        case BoronCore::Enums::Keys::Seven: return "7";
        case BoronCore::Enums::Keys::Eight: return "8";
        case BoronCore::Enums::Keys::Nine: return "9";
        case BoronCore::Enums::Keys::Space: return " ";

        case BoronCore::Enums::Keys::Dot: return ".";
        case BoronCore::Enums::Keys::Comma: return ",";
        case BoronCore::Enums::Keys::KeyPadDecimal: return ",";
        
        default: return "";
    }
}
