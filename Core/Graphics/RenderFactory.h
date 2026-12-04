#pragma once

#include <memory>

class IRenderer;

class RenderFactory {
public:
	static std::unique_ptr<IRenderer> Create();
};