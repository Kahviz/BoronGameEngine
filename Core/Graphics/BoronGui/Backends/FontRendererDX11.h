#pragma once

#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>

#include "Font/IFontRenderer.h"
#include "FontLoaderDX11.h"
#include "FontDrawingStruct.h"

#ifdef DrawText //Some windows shii
#undef DrawText
#endif

namespace Borongui {
class FontRendererDX11 : public Borongui::IFontRenderer {
public:
	FontRendererDX11() = default;

	FontRendererDX11(const FontRendererDX11&) = delete;
	FontRendererDX11& operator=(const FontRendererDX11&) = delete;

	FontRendererDX11(FontRendererDX11&&) = delete;
	FontRendererDX11& operator=(FontRendererDX11&&) = delete;

	bool IInit() override;
	bool Destroy() override;
	bool ReSize(const GPUVector2& p_newSize) override;

	bool DrawText(const Borongui::FontDrawingStruct& p_fontDrawingStruct) override;

	void UploadTextToBatch(const FontDrawingStruct& p_fontDrawingStruct) override;
	void DrawBatch() override;
private:
	bool CompileShaders();

	bool CreateInputLayout();
	bool CreateBuffers();
	bool CreateConstantBuffer();
	bool CreateSamplerState();

	bool ResizeBuffers();

	bool UploadText(const Borongui::TextLayout& p_textLayout);
	bool BindShaders();
	bool BindInputLayout();
	bool BindBuffers();
	bool BindFontTexture(const Borongui::FontLoaderDX11& p_fontLoader);
	bool BindSampler();
	bool Draw();
	bool UpdateConstantBuffers();
	bool UploadBatch();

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

	GPUVector2 m_lastSize = { 0,0 };

	std::vector<FontVertex> m_batchVertices{};
	std::vector<uint32_t> m_batchIndices{};

	const Borongui::FontLoaderDX11* m_batchFontLoader = nullptr;

	UINT m_vertexCapacity = 0;
	UINT m_indexCapacity = 0;
};
};