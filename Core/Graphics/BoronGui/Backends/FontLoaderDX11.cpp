#include "FontLoaderDX11.h"

#include <vector>

#include "Logger/Logger.h"
#include "BGE_ASSERTS.h"
#include "BoronGui.h"

bool Borongui::FontLoaderDX11::ILoad(Borongui::FontLoadingStruct& p_fontLoadingStruct) {
    m_fontLoadingStruct = p_fontLoadingStruct;

    if (!CreateFontTexture()) {
        CreateError("Cannot load the font because CreateFontTexture() failed");
        return false;
    }

	return true;
}

bool Borongui::FontLoaderDX11::CreateFontTexture() {
    D3D11_TEXTURE2D_DESC desc{};

    desc.Width = static_cast<UINT>(m_fontLoadingStruct.font->getAtlasSize().x);
    desc.Height = static_cast<UINT>(m_fontLoadingStruct.font->getAtlasSize().y);

    desc.MipLevels = 1;
    desc.ArraySize = 1;

    desc.Format = DXGI_FORMAT_R8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;

    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    desc.CPUAccessFlags = 0;
    desc.MiscFlags = 0;

    D3D11_SUBRESOURCE_DATA data{};

    data.pSysMem = m_fontLoadingStruct.font->getAtlasPixels().data();
    data.SysMemPitch = m_fontLoadingStruct.font->getAtlasSize().x * sizeof(uint8_t);
    data.SysMemSlicePitch = 0;

    if (!BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device.dx11Device->CreateTexture2D(&desc, &data, &m_fontTexture), "Failed to create fontTexture")) {
        return false;
    }

    if (!BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device.dx11Device->CreateShaderResourceView(m_fontTexture.Get(), nullptr, &m_fontTextureSRV),"Failed to create srv for font")) {
        return false;
    }

    return true;
}

ID3D11ShaderResourceView& Borongui::FontLoaderDX11::getFontTextureSRV() const {
    return *m_fontTextureSRV.Get();
}

const Borongui::FontLoadingStruct& Borongui::FontLoaderDX11::getFontLoadingStruct() const {
    return m_fontLoadingStruct;
}