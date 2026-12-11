#pragma once

#include <d3d11.h>

#include "Font/IFontLoader.h"
#include "BoronGuiTypes.h"

namespace Borongui {
class FontLoaderDX11 : public Borongui::IFontLoader {
public:
	bool ILoad(Borongui::FontLoadingStruct& p_fontLoadingStruct) override;

	ID3D11ShaderResourceView& getFontTextureSRV() const;
	const Borongui::FontLoadingStruct& getFontLoadingStruct() const;
private:
	bool CreateFontTexture();

	Borongui::FontLoadingStruct m_fontLoadingStruct{};

	Microsoft::WRL::ComPtr<ID3D11Texture2D> m_fontTexture{};
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_fontTextureSRV{};
};
};