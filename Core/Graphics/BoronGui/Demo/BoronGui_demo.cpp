#include "BoronGui_demo.h"

#include "Mouse/Mouse.h"
#include "BoronGui.h"

#include "Widgets/Checkbox.h"
#include "Widgets/Frame.h"

#include "Layout/Layout.h"

#include "GLOBALS.h"

void BoronGui_demo::makeDemo(IRenderer& p_renderer) {
    const float& sW = static_cast<float>(screen_width);
    const float& sH = static_cast<float>(screen_height);
    
    static Borongui::Frame backround{};

    backround.setZIndex(99);
    backround.setSize({ 200,400 });
    backround.setPositionPersentage(0.45f, 0.45f);

    static Borongui::CheckBox checkBox{};

    checkBox.setSize({ 50,50 });
    checkBox.setPosition({ 0, 0 });
    checkBox.setZIndex(100);

    if (checkBox.wasClicked()) {
        Mouse::resetMouseButtons();

        checkBox.check(p_renderer);
    }

    static Borongui::Layout layout{};

    layout.setOwner(backround);
    layout.add(checkBox);
    layout.update();

    BoronGui::SubmitWidget(backround);
    BoronGui::SubmitWidget(checkBox);
}
