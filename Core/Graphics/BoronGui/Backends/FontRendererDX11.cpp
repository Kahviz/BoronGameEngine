#include "FontRendererDX11.h"

#include "BoronGui.h"

const bool& Borongui::FontRendrerDX11::IInit() {
	if (!CompileShaders()) {
		CreateError("Failed to compile dx11 text shaders");
		return false;
	}

	return true;
}

const bool& Borongui::FontRendrerDX11::Destroy() {
	return true;
}

const bool& Borongui::FontRendrerDX11::UploadText(const Borongui::TextLayout& p_textLayout) {
	return true;
}

const bool& Borongui::FontRendrerDX11::DrawText(const Borongui::Font& p_font) {
	return true;
}

const bool& Borongui::FontRendrerDX11::CompileShaders() {
    Borongui::BoronGuiNeeds& boronGuiNeeds = BoronGui::getBackend()->getBoronGuiNeeds();

    ComPtr<ID3DBlob> errorBlob{};

    std::filesystem::path vertexShaderPath = std::filesystem::path(BORONGUI_SHADER_DIR) / "DX11" / "TextVertexShader.hlsl";
    std::filesystem::path pixelShaderPath = std::filesystem::path(BORONGUI_SHADER_DIR) / "DX11" / "TextPixelShader.hlsl";

    if (BGE_ASSERT_HRESULT(D3DCompileFromFile(
        vertexShaderPath.c_str(),
        nullptr,
        D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "main",
        "vs_5_0",
        0,
        0,
        &m_vertexShaderBlob,
        &errorBlob
    ), "Failed to compile vertexShader")) {
        return false;
    }

    if (BGE_ASSERT_HRESULT(D3DCompileFromFile(
        pixelShaderPath.c_str(),
        nullptr,
        D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "main",
        "ps_5_0",
        0,
        0,
        &m_pixelShaderBlob,
        &errorBlob
    ), "Failed to compile pixerShader")) {
        return false;
    }
    
    if (!BGE_ASSERT_HRESULT(boronGuiNeeds.device->CreateVertexShader(m_vertexShaderBlob->GetBufferPointer(), m_vertexShaderBlob->GetBufferSize(), nullptr, &m_vertexShader), "Failed to create vertexShader!")) {
        return false;
    }

    CreateInfo("VertexShader compiled successfully!");

    if (!BGE_ASSERT_HRESULT(boronGuiNeeds.device->CreatePixelShader(m_pixelShaderBlob->GetBufferPointer(), m_pixelShaderBlob->GetBufferSize(), nullptr, &m_pixelShader), "Failed to create pixelShader!")) {
        return false;
    }

    CreateInfo("PixelShader compiled successfully!");

	return true;
}
