#pragma once

#include "Runtime/Layer/ILayer.h"

namespace BoronCore {
class GuiLayer : public BoronCore::ILayer {
public:
	void onAttach() override;
	void onDetach() override;

	void begin() override;
	void end() override;
	void onGuiRender() override;
private:

};
}