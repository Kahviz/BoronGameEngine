#pragma once

#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>

#include "Font/IFontRenderer.h"
#include "FontLoaderDX11.h"

#ifdef DrawText //Some windows shii
#undef DrawText
#endif

namespace Borongui {
class FontRendrerDX11 : public Borongui::IFontRenderer {
public:
	const bool& IInit() override;
	const bool& Destroy() override;

	const bool& DrawText(const Borongui::Text& p_text) override;
private:
	const bool& CompileShaders();

	const bool& CreateInputLayout();
	const bool& CreateBuffers();
	const bool& CreateConstantBuffer();
	const bool& CreateSamplerState();

	const bool& ResizeBuffers();

	const bool& UploadText(const Borongui::TextLayout& p_textLayout);
	const bool& BindShaders();
	const bool& BindInputLayout();
	const bool& BindBuffers();
	const bool& BindFontTexture(const Borongui::FontLoaderDX11& p_fontLoader);
	const bool& BindSampler();

	Microsoft::WRL::ComPtr<ID3DBlob> m_vertexShaderBlob{};
	Microsoft::WRL::ComPtr<ID3DBlob> m_pixelShaderBlob{};

	Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader{};
	Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader{};

	Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout{};

	Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer{};
	Microsoft::WRL::ComPtr<ID3D11Buffer> m_indexBuffer{};

	Microsoft::WRL::ComPtr<ID3D11Buffer> m_viewportConstantBuffer{};

	Microsoft::WRL::ComPtr<ID3D11SamplerState> m_samplerState{};

	uint32_t m_currentVertexCount = 0;
	uint32_t m_currentIndexCount = 0;

	uint32_t m_allocetedVertexCount = 120;
	uint32_t m_allocetedIndexCount = 144;
};
};