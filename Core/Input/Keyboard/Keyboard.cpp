#include "Keyboard.h"
#include "Logger/Logger.h"

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        Keyboard::s_lastKey = static_cast<Boron::Keys>(key);
        Keyboard::s_lastKeyOnce = static_cast<Boron::Keys>(key);
    }
}

void Keyboard::Init(GLFWwindow* window) {
    if (!s_inited) {
        glfwSetKeyCallback(window, keyCallback);
        s_window = window;

        s_inited = true;
    }
}

bool Keyboard::isHeld(Boron::Keys key) {
    if (!s_inited) {
        CreateError("Keyboard class not initiliazed!");
        return false; 
    }

    return glfwGetKey(s_window, static_cast<int>(key)) == GLFW_PRESS;
}

Boron::Keys Keyboard::getLastPressedKey() {
    if (!s_inited) {
        CreateError("Keyboard class not initiliazed!");
        return {};
    }

    return s_lastKey;
}

Boron::Keys Keyboard::getLastPressedKeyOnce() {
    if (!s_inited) {
        CreateError("Keyboard class not initiliazed!");
        return {};
    }

    Boron::Keys key = s_lastKeyOnce;

    s_lastKeyOnce = Boron::Keys::None;

    return key;
}

const char* Keyboard::KeyToString(Boron::Keys key) {
    switch (key) {
        case Boron::Keys::A: return "A";
        case Boron::Keys::B: return "B";
        case Boron::Keys::C: return "C";
        case Boron::Keys::D: return "D";
        case Boron::Keys::E: return "E";
        case Boron::Keys::F: return "F";
        case Boron::Keys::G: return "G";
        case Boron::Keys::H: return "H";
        case Boron::Keys::I: return "I";
        case Boron::Keys::J: return "J";
        case Boron::Keys::K: return "K";
        case Boron::Keys::L: return "L";
        case Boron::Keys::M: return "M";
        case Boron::Keys::N: return "N";
        case Boron::Keys::O: return "O";
        case Boron::Keys::P: return "P";
        case Boron::Keys::Q: return "Q";
        case Boron::Keys::R: return "R";
        case Boron::Keys::S: return "S";
        case Boron::Keys::T: return "T";
        case Boron::Keys::U: return "U";
        case Boron::Keys::V: return "V";
        case Boron::Keys::W: return "W";
        case Boron::Keys::X: return "X";
        case Boron::Keys::Y: return "Y";
        case Boron::Keys::Z: return "Z";
        case Boron::Keys::One: return "1";
        case Boron::Keys::Two: return "2";
        case Boron::Keys::Three: return "3";
        case Boron::Keys::Four: return "4";
        case Boron::Keys::Five: return "5";
        case Boron::Keys::Six: return "6";
        case Boron::Keys::Seven: return "7";
        case Boron::Keys::Eight: return "8";
        case Boron::Keys::Nine: return "9";        
        case Boron::Keys::Space: return " ";        
        
        default: return "";
    }
}
