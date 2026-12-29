#include "BoronGui_demo.h"

#include "Mouse/Mouse.h"
#include "BoronGui.h"

#include "Widgets/Checkbox.h"
#include "Widgets/Frame.h"

#include "GLOBALS.h"

void BoronGui_demo::makeDemo(IRenderer& p_renderer) {
    const float& sW = static_cast<float>(screen_width);
    const float& sH = static_cast<float>(screen_height);
    
    static Borongui::Frame frame{};

    frame.setZIndex(99);
    frame.setSize({ 200,400 });
    frame.setPositionPersentage(0.45f, 0.45f);

    BoronGui::SubmitWidget(frame);

    static Borongui::CheckBox checkBox{};

    checkBox.setSize({ 50,50 }, true);
    checkBox.setPosition(100, 100);
    checkBox.setZIndex(100);

    BoronGui::SubmitWidget(checkBox);

    if (checkBox.wasClicked()) {
        Mouse::resetMouseButtons();

        checkBox.check(p_renderer);
    }
}
