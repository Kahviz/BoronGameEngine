#pragma once

#include "Font/IFontRenderer.h"

#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>

#ifdef DrawText //Some windows shii
#undef DrawText
#endif

namespace Borongui {
class FontRendrerDX11 : public Borongui::IFontRenderer {
public:
	const bool& IInit() override;
	const bool& Destroy() override;

	const bool& UploadText(const Borongui::TextLayout& p_textLayout) override;
	const bool& DrawText(const Borongui::Font& p_font) override;
private:
	const bool& CompileShaders();

	Microsoft::WRL::ComPtr<ID3DBlob> m_vertexShaderBlob{};
	Microsoft::WRL::ComPtr<ID3DBlob> m_pixelShaderBlob{};

	Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader{};
	Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader{};
};
};