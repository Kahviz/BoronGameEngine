#include "FontRendererDX11.h"

#include "GLOBALS.h"

#if DIRECTX11 == 1
#include "BGE_ASSERTS.h"

#include "BoronGui.h"
#include "FontLoaderDX11.h"

bool Borongui::FontRendererDX11::IInit() {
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

bool Borongui::FontRendererDX11::Destroy() {
    m_currentIndexCount = 0;
    m_allocetedIndexCount = 0;

    m_currentVertexCount = 0;
    m_allocetedVertexCount = 0;

	return true;
}

bool Borongui::FontRendererDX11::ReSize(const GPUVector2& p_newSize) {
    if (m_lastSize.x == p_newSize.x || m_lastSize.y == p_newSize.y) {
        return false;
    }

    m_lastSize = p_newSize;

    if (!UpdateConstantBuffers()) {
        CreateError("Failed to UpdateConstantBuffers");
        return false;
    }

    return true;
}

bool Borongui::FontRendererDX11::UploadText(const Borongui::TextLayout& p_textLayout) {
    const std::vector<FontVertex>& vertices = p_textLayout.getVertices();
    const std::vector<uint32_t>& indices = p_textLayout.getIndices();

    if (vertices.empty() || indices.empty()) {
        CreateInfo("Verts or indices are empty");
        return false;
    }

    if (m_vertexBuffer.Get() == nullptr || m_indexBuffer == nullptr) {
        CreateError("VertexBuffer or indexbuffer is nullptr");

        return false;
    }

    const UINT vertexSize = static_cast<UINT>(vertices.size() * sizeof(FontVertex));
    const UINT indexSize = static_cast<UINT>(indices.size() * sizeof(uint32_t));

    if (vertices.size() > m_allocetedVertexCount || indices.size() > m_allocetedIndexCount) {
        if (!ResizeBuffers()) {
            return false;
        }
    }

    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext.Get();

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    D3D11_MAPPED_SUBRESOURCE mapped{};

    BGE_ASSERT_HRESULT(context->Map(m_vertexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped), "Failed to map vertexBuffer");

    memcpy(mapped.pData, vertices.data(), vertexSize);

    context->Unmap(m_vertexBuffer.Get(), 0);

    BGE_ASSERT_HRESULT(context->Map(m_indexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped), "Failed to map indexBuffer");

    memcpy(mapped.pData, indices.data(), indexSize);
    context->Unmap(m_indexBuffer.Get(), 0);

    m_currentIndexCount = static_cast<uint32_t>(indices.size());
    m_currentVertexCount = static_cast<uint32_t>(vertices.size());

	return true;
}

bool Borongui::FontRendererDX11::DrawText(const FontDrawingStruct& p_fontDrawingStruct) {
    if (!UploadText(p_fontDrawingStruct.text->getTextLayout())) {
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

    auto* fontLoader = dynamic_cast<const Borongui::FontLoaderDX11*>(p_fontDrawingStruct.fontLoader); //TODO: MAKE THIS NOT USE THIS SHITTY CAST

    if (!fontLoader) {
        return false;
    }

    if (!BindFontTexture(*fontLoader)) {
        CreateError("Failed to bindFontTexture");
        return false;
    }

    if (!Draw()) {
        CreateError("Failed to Draw");
        return false;
    }

    return true;
}

bool Borongui::FontRendererDX11::BindShaders() {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext.Get();

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    context->PSSetShader(m_pixelShader.Get(), nullptr, 0);

    return true;
}

bool Borongui::FontRendererDX11::BindInputLayout() {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext.Get();

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    context->IASetInputLayout(m_inputLayout.Get());

    return true;
}

bool Borongui::FontRendererDX11::BindBuffers() {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext.Get();

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    context->VSSetConstantBuffers(0, 1, m_viewportConstantBuffer.GetAddressOf());

    UINT stride = sizeof(FontVertex);
    UINT offset = 0;

    context->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    context->IASetIndexBuffer(m_indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);

    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    return true;
}

bool Borongui::FontRendererDX11::BindFontTexture(const Borongui::FontLoaderDX11& p_fontLoader) {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext.Get();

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

bool Borongui::FontRendererDX11::BindSampler() {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext.Get();

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    context->PSSetSamplers(0, 1, m_samplerState.GetAddressOf());
    return true;
}

bool Borongui::FontRendererDX11::Draw() {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext.Get();

    if (!context) {
        CreateError("Context doesnt exist");
        return false;
    }

    context->DrawIndexed(m_currentIndexCount, 0, 0);

    return true;
}

bool Borongui::FontRendererDX11::UpdateConstantBuffers() {
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext.Get();

    if (!context) {
        CreateError("Context is doesnt exist");
        return false;
    }

    D3D11_MAPPED_SUBRESOURCE mapped{};

    if (!BGE_ASSERT_HRESULT(context->Map(m_viewportConstantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped), "Failed to map viewport constant buffer")) {
        return false;
    }

    float viewportData[4] = {
        static_cast<float>(screen_width),
        static_cast<float>(screen_height),
        0.0f,
        0.0f
    };

    memcpy(mapped.pData, viewportData, sizeof(viewportData));
    context->Unmap(m_viewportConstantBuffer.Get(), 0);
    
    return true;
}

bool Borongui::FontRendererDX11::CreateInputLayout() {
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(FontVertex, color), D3D11_INPUT_PER_VERTEX_DATA, 0},
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(FontVertex, position), D3D11_INPUT_PER_VERTEX_DATA, 0},
        { "GUIPOS", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(FontVertex, guiPos), D3D11_INPUT_PER_VERTEX_DATA, 0},
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(FontVertex, uv), D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    if (!BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device.dx11Device->CreateInputLayout(layout, ARRAYSIZE(layout), m_vertexShaderBlob->GetBufferPointer(), m_vertexShaderBlob->GetBufferSize(), &m_inputLayout), "Failed to create inputLayout")) {
        return false;
    }

    return true;
}
void Borongui::FontRendererDX11::UploadTextToBatch(const FontDrawingStruct& p_fontDrawingStruct) {
    auto* fontLoader = dynamic_cast<const Borongui::FontLoaderDX11*>(p_fontDrawingStruct.fontLoader);

    if (!fontLoader) {
        CreateError("Failed to cast fontloader to FontLoaderDX11");
        return;
    }

    m_batchFontLoader = fontLoader;

    const Borongui::TextLayout& layout = p_fontDrawingStruct.text->getTextLayout();
    const std::vector<FontVertex>& verts = layout.getVertices();
    const std::vector<uint32_t>& indicies = layout.getIndices();

    const uint32_t baseVertex = static_cast<uint32_t>(m_batchVertices.size());

    m_batchVertices.insert(m_batchVertices.end(), verts.begin(), verts.end());

    for (uint32_t index : indicies) {
        m_batchIndices.push_back(index + baseVertex);
    }
}

void Borongui::FontRendererDX11::DrawBatch() {
    if (m_batchIndices.empty() || m_batchVertices.empty() || !m_batchFontLoader) {
        return;
    }

    if (!UploadBatch()) {
        CreateError("Failed to UploadBatch");
        return;
    }

    if (!BindShaders()) { 
        CreateError("Failed to BindShaders");
        return;
    }

    if (!BindInputLayout()) { 
        CreateError("Failed to BindInputLayout");
        return;
    }

    if (!BindBuffers()) { 
        CreateError("Failed to BindBuffers");
        return;
    }

    if (!BindSampler()) { 
        CreateError("Failed to bindSampler");
        return;
    }

    if (!BindFontTexture(*m_batchFontLoader)) { 
        CreateError("Failed to bindFontTexture");
        return; 
    }

    m_currentIndexCount = static_cast<uint32_t>(m_batchIndices.size());

    if (!Draw()) {
        CreateError("Failed to draw batch!");
    }

    m_batchVertices.clear();
    m_batchIndices.clear();
}

bool Borongui::FontRendererDX11::UploadBatch() {
    ID3D11Device* device = BoronGui::getBackend()->getBoronGuiNeeds().device.dx11Device.Get();
    ID3D11DeviceContext* context = BoronGui::getBackend()->getBoronGuiNeeds().deviceContext.Get();

    const UINT vertexSize = static_cast<UINT>(m_batchVertices.size() * sizeof(FontVertex));
    const UINT indexSize = static_cast<UINT>(m_batchIndices.size() * sizeof(uint32_t));

    if (!m_vertexBuffer || vertexSize > m_vertexCapacity) {
        m_vertexBuffer.Reset();
        m_vertexCapacity = std::max<UINT>(vertexSize * 2, 64 * 1024);

        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth = m_vertexCapacity;
        desc.Usage = D3D11_USAGE_DYNAMIC;
        desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

        if (!BGE_ASSERT_HRESULT(device->CreateBuffer(&desc, nullptr, m_vertexBuffer.GetAddressOf()), "Failed to create vertex buffer")) {
            return false;
        }
    }

    if (!m_indexBuffer || indexSize > m_indexCapacity) {
        m_indexBuffer.Reset();
        m_indexCapacity = std::max<UINT>(indexSize * 2, 32768); //32768 precalculated from 32 * 1024

        D3D11_BUFFER_DESC desc{};

        desc.ByteWidth = m_indexCapacity;
        desc.Usage = D3D11_USAGE_DYNAMIC;
        desc.BindFlags = D3D11_BIND_INDEX_BUFFER;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

        if (!BGE_ASSERT_HRESULT(device->CreateBuffer(&desc, nullptr, m_indexBuffer.GetAddressOf()), "Failed to create index buffer")) {
            return false;
        }
    }

    D3D11_MAPPED_SUBRESOURCE mapped{};

    if (!BGE_ASSERT_HRESULT(context->Map(m_vertexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped),"Failed to map vertex buffer")) {
        return false;
    }

    memcpy(mapped.pData, m_batchVertices.data(), vertexSize);
    context->Unmap(m_vertexBuffer.Get(), 0);

    if (!BGE_ASSERT_HRESULT(context->Map(m_indexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped), "Failed to map index buffer")) {
        return false;
    }

    memcpy(mapped.pData, m_batchIndices.data(), indexSize);
    context->Unmap(m_indexBuffer.Get(), 0);

    return true;
}

bool Borongui::FontRendererDX11::CompileShaders() {
    if (!BoronGui::isInited()) {
        CreateError("Init Borongui before initing fontRendrer");
        return false;
    }

    Borongui::BoronGuiNeedsStruct& boronGuiNeeds = BoronGui::getBackend()->getBoronGuiNeeds();

    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob{};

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
    
    if (!BGE_ASSERT_HRESULT(boronGuiNeeds.device.dx11Device->CreateVertexShader(m_vertexShaderBlob->GetBufferPointer(), m_vertexShaderBlob->GetBufferSize(), nullptr, &m_vertexShader), "Failed to create vertexShader!")) {
        return false;
    }

    CreateInfo("VertexShader compiled successfully!");

    if (!BGE_ASSERT_HRESULT(boronGuiNeeds.device.dx11Device->CreatePixelShader(m_pixelShaderBlob->GetBufferPointer(), m_pixelShaderBlob->GetBufferSize(), nullptr, &m_pixelShader), "Failed to create pixelShader!")) {
        return false;
    }

    CreateInfo("PixelShader compiled successfully!");

	return true;
}

bool Borongui::FontRendererDX11::CreateBuffers() {
    D3D11_BUFFER_DESC vertexBufferDesc{};

    vertexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    vertexBufferDesc.ByteWidth = sizeof(FontVertex) * m_allocetedVertexCount;
    vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vertexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (!BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device.dx11Device->CreateBuffer(&vertexBufferDesc, nullptr, &m_vertexBuffer), "Failed to create vertexBuffer")) {
        return false;
    }
    CreateInfo("VertexBuffer created succelful");

    D3D11_BUFFER_DESC indexBufferDesc{};

    indexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    indexBufferDesc.ByteWidth = sizeof(uint32_t) * m_allocetedIndexCount;
    indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    indexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (!BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device.dx11Device->CreateBuffer(&indexBufferDesc, nullptr, &m_indexBuffer), "Failed to create indexBuffer")) {
        return false;
    }

    CreateInfo("IndexBuffer created succelful");

    return true;
}

bool Borongui::FontRendererDX11::ResizeBuffers() {
    m_vertexBuffer.Reset();
    m_indexBuffer.Reset();

    m_allocetedVertexCount *= 2;
    m_allocetedIndexCount *= 2;

    if (!CreateBuffers()) {
        CreateError("Failed to resize buffers");
        return false;
    }

    return true;
}

bool Borongui::FontRendererDX11::CreateConstantBuffer() {
    D3D11_BUFFER_DESC desc{};

    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.ByteWidth = 16;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (!BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device.dx11Device->CreateBuffer(&desc, nullptr, m_viewportConstantBuffer.GetAddressOf()), "Failed to create viewportConstantBuffer")) {
        return false;
    }

    assert(m_viewportConstantBuffer.Get() != nullptr);

    return true;
}

bool Borongui::FontRendererDX11::CreateSamplerState() {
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

    BGE_ASSERT_HRESULT(BoronGui::getBackend()->getBoronGuiNeeds().device.dx11Device->CreateSamplerState(&desc, &m_samplerState), "Failed to create samplerState");

    return true;
}
#endif