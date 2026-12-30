#pragma once

#include <GLFW/glfw3.h>

#include "Runtime/Layer/ILayer.h"
#include "Window/Window.h"

namespace BoronCore {
class GuiLayer : public BoronCore::ILayer {
public:
	void onAttach() override;
	void onDetach() override;

	void begin() override;
	void end() override;
	void onGuiRender() override;

	void setWindow(Window& p_window);

	[[nodiscard]] const Window& getWindow() const;
	[[nodiscard]] Window* getWindow();
private:
	Window* m_window{};
	bool m_guiInited = false;
};
}