#include "FontRendererDX11.h"

#include "BoronGui.h"
#include "FontLoaderDX11.h"

const bool& Borongui::FontRendrerDX11::IInit() {
	if (!CompileShaders()) {
		CreateError("Failed to compile dx11 text shaders");
		return false;
	}

    if (!CreateInputLayout()) {
        CreateError("Failed to create inputLayout");
        return false;
    }

    if (!CreateBuffers()) {
        CreateError("Failed to create vertex or index buffers");
        return false;
    }

    if (!CreateConstantBuffer()) {
        CreateError("Failed to create constantBuffers");
        return false;
    }

    if (!CreateSamplerState()) {
        CreateError("Failed to create samplerState");
        return false;
    }
    CreateInfo("FontRenderer for DX11 text is inited");

	return true;
}

const bool& Borongui::FontRendrerDX11::Destroy() {
	return true;
}

const bool& Borongui::FontRendrerDX11::UploadText(const Borongui::TextLayout& p_textLayout) {
    const std::vector<FontVertex>& vertices = p_textLayout.getVertices();
    const std::vector<uint32_t>& indices = p_textLayout.getIndices();

    if (vertices.empty() || indices.empty()) {
        return false;
    }

    const UINT vertexSize = static_cast<UINT>(vertices.size() * sizeof(FontVertex));
    const UINT indexSize = static_cast<UINT>(indices.size() * sizeof(uint32_t));

    if (indexSize >= m_allocetedIndexCount || vertexSize >= m_allocetedVertexCount) {
        ResizeBuffers();
    }

    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext;

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    D3D11_MAPPED_SUBRESOURCE mapped{};

    context->Map(m_vertexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);

    memcpy(mapped.pData, vertices.data(), vertexSize);
    context->Unmap(m_vertexBuffer.Get(), 0);

    context->Map(m_indexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);

    memcpy(mapped.pData, indices.data(), indexSize);
    context->Unmap(m_indexBuffer.Get(), 0);

	return true;
}

const bool& Borongui::FontRendrerDX11::DrawText(const Borongui::Text& p_text) {
    if (!UploadText(p_text.getTextLayout())) {
        CreateError("Failed to UploadText");
        return false;
    }
    
    if (!BindShaders()) {
        CreateError("Failed to BindShaders");
        return false;
    }

    if (!BindInputLayout()) {
        CreateError("Failed to BindInputLayout");
        return false;
    }

    if (!BindBuffers()) {
        CreateError("Failed to BindBuffers");
        return false;
    }

    if (!BindSampler()) {
        CreateError("Failed to bindSampler");
        return false;
    }

    return true;
}

const bool& Borongui::FontRendrerDX11::BindShaders() {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext;

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    context->PSSetShader(m_pixelShader.Get(), nullptr, 0);

    return true;
}

const bool& Borongui::FontRendrerDX11::BindInputLayout() {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext;

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    context->IASetInputLayout(m_inputLayout.Get());

    return true;
}

const bool& Borongui::FontRendrerDX11::BindBuffers() {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext;

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    context->PSSetConstantBuffers(0, 1, &m_viewportConstantBuffer);

    UINT stride = sizeof(FontVertex);
    UINT offset = 0;

    context->IASetVertexBuffers(0, 1, &m_vertexBuffer, &stride, &offset);
    context->IASetIndexBuffer(m_indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);

    return true;
}

const bool& Borongui::FontRendrerDX11::BindFontTexture(const FontLoaderDX11& p_fontLoader) {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext;

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    ID3D11ShaderResourceView* srv = &p_fontLoader.getFontTextureSRV();

    if (!srv) {
        CreateError("Font texture SRV doesn't exist");
        return false;
    }

    context->PSSetShaderResources(0, 1, &srv);

    return true;
}

const bool& Borongui::FontRendrerDX11::BindSampler() {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext;

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    context->PSSetSamplers(0, 1, &m_samplerState);
    return true;
}

const bool& Borongui::FontRendrerDX11::CreateInputLayout() {
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(FontVertex, uv), D3D11_INPUT_PER_VERTEX_DATA, 0},
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(FontVertex, uv), D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    if (!BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device->CreateInputLayout(
        layout, ARRAYSIZE(layout), m_vertexShaderBlob->GetBufferPointer(), m_vertexShaderBlob->GetBufferSize(), &m_inputLayout
    ), "Failed to create inputLayout")) {
        return false;
    }

    return true;
}

const bool& Borongui::FontRendrerDX11::CompileShaders() {
    Borongui::BoronGuiNeeds& boronGuiNeeds = BoronGui::getBackend()->getBoronGuiNeeds();

    ComPtr<ID3DBlob> errorBlob{};

    std::filesystem::path vertexShaderPath = std::filesystem::path(BORONGUI_SHADER_DIR) / "DX11" / "TextVertexShader.hlsl";
    std::filesystem::path pixelShaderPath = std::filesystem::path(BORONGUI_SHADER_DIR) / "DX11" / "TextPixelShader.hlsl";

    if (!BGE_ASSERT_HRESULT(D3DCompileFromFile(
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

    if (!BGE_ASSERT_HRESULT(D3DCompileFromFile(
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

const bool& Borongui::FontRendrerDX11::CreateBuffers() {
    D3D11_BUFFER_DESC vertexBufferDesc{};

    vertexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    vertexBufferDesc.ByteWidth = sizeof(FontVertex) * m_allocetedVertexCount;
    vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vertexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (!BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device->CreateBuffer(&vertexBufferDesc, nullptr, &m_vertexBuffer), "Failed to create vertexBuffer")) {
        return false;
    }
    
    D3D11_BUFFER_DESC indexBufferDesc{};

    indexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    indexBufferDesc.ByteWidth = sizeof(uint32_t) * m_allocetedVertexCount;
    indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    indexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (!BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device->CreateBuffer(&indexBufferDesc, nullptr, &m_indexBuffer), "Failed to create indexBuffer")) {
        return false;
    }

    return true;
}

const bool& Borongui::FontRendrerDX11::ResizeBuffers() {
    m_vertexBuffer.Reset();
    m_indexBuffer.Reset();

    m_allocetedVertexCount += 120;
    m_allocetedIndexCount += 144;

    CreateBuffers();

    return true;
}

const bool& Borongui::FontRendrerDX11::CreateConstantBuffer() {
    D3D11_BUFFER_DESC desc{};

    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.ByteWidth = 16;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (!BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device->CreateBuffer(&desc, nullptr, m_viewportConstantBuffer.GetAddressOf()), "Failed to create viewportConstantBuffer")) {
        return false;
    }

    assert(m_viewportConstantBuffer.Get() != nullptr);

    return true;
}

const bool& Borongui::FontRendrerDX11::CreateSamplerState() {
    D3D11_SAMPLER_DESC desc{};

    desc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;

    desc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    desc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;

    desc.MipLODBias = 0.0f;
    desc.MaxAnisotropy = 1;

    desc.ComparisonFunc = D3D11_COMPARISON_NEVER;

    desc.BorderColor[0] = 0.0f;
    desc.BorderColor[1] = 0.0f;
    desc.BorderColor[2] = 0.0f;
    desc.BorderColor[3] = 0.0f;

    desc.MinLOD = 0.0f;
    desc.MaxLOD = D3D11_FLOAT32_MAX;

    BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device->CreateSamplerState(&desc, &m_samplerState), "Failed to create samplerState");

    return true;
}