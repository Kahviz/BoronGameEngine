#pragma once

#include <memory>

class IRenderer;

class RenderFactory {
public:
	std::unique_ptr<IRenderer> Create();
};