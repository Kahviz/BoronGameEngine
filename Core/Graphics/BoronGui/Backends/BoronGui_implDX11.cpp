#include "BoronGui_implDX11.h"

#include <filesystem>

#include "IBackend.h"
#include "GuiTexture/GuiTextureManager.h"

Borongui::BoronGuiNeedsStruct Borongui::BoronGui_implDX11::s_boronGuiNeeds{};

Microsoft::WRL::ComPtr<ID3D11Buffer> Borongui::BoronGui_implDX11::s_vertexBuffer{};
Microsoft::WRL::ComPtr<ID3D11Buffer> Borongui::BoronGui_implDX11::s_indexBuffer{};

Microsoft::WRL::ComPtr<ID3D11InputLayout> Borongui::BoronGui_implDX11::s_inputLayout{};

Microsoft::WRL::ComPtr<ID3D11VertexShader> Borongui::BoronGui_implDX11::s_vertexShader{};
Microsoft::WRL::ComPtr<ID3D11PixelShader> Borongui::BoronGui_implDX11::s_pixelShader{};

Microsoft::WRL::ComPtr<ID3DBlob> Borongui::BoronGui_implDX11::s_vertexShaderBlob{};
Microsoft::WRL::ComPtr<ID3DBlob> Borongui::BoronGui_implDX11::s_pixelShaderBlob{};

Microsoft::WRL::ComPtr<ID3D11BlendState> Borongui::BoronGui_implDX11::s_blendState{};

Microsoft::WRL::ComPtr<ID3D11RasterizerState> Borongui::BoronGui_implDX11::s_rasterizerState{};

UINT Borongui::BoronGui_implDX11::s_indexCount{};

Microsoft::WRL::ComPtr<ID3D11Buffer> Borongui::BoronGui_implDX11::s_viewportConstantBuffer{};

GPUVector2 Borongui::BoronGui_implDX11::s_viewportSize{};

std::vector<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> Borongui::BoronGui_implDX11::s_textures{};
Microsoft::WRL::ComPtr<ID3D11SamplerState> Borongui::BoronGui_implDX11::s_samplerState{};

Microsoft::WRL::ComPtr<ID3D11DepthStencilState> Borongui::BoronGui_implDX11::s_depthStencilState{};

#include <d3dcompiler.h>
#pragma comment(lib, "d3dcompiler.lib")

void Borongui::BoronGui_implDX11::Init() {
    CreateInfo("Initing BoronGui DX11 backend!");

    if (!s_boronGuiNeeds.device.dx11Device || !s_boronGuiNeeds.dx11.deviceContext) {
        CreateError("DX11 Device or Context is nullptr");
        return;
    }

    CreateViewportConstantBuffer();

    if (s_viewportSize.x > 0 && s_viewportSize.y > 0) {
        UpdateViewportConstantBuffer(s_viewportSize);
    }

    CreateDepthStencilState();
    CreateSamplerState();
    InitShaders();
    InitGraphics();
    CreateRasterizerState();
    CreateBlendState();
    InitInputLayout();
}

void Borongui::BoronGui_implDX11::CreateSamplerState() {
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

    BGE_ASSERT_HRESULT(s_boronGuiNeeds.device.dx11Device->CreateSamplerState(&desc, &s_samplerState), "Failed to create samplerState");
}

void Borongui::BoronGui_implDX11::CreateViewportConstantBuffer() {
    D3D11_BUFFER_DESC desc{};

    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.ByteWidth = 16;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    BGE_ASSERT_HRESULT(s_boronGuiNeeds.device.dx11Device->CreateBuffer(
        &desc,
        nullptr,
        s_viewportConstantBuffer.GetAddressOf()
    ), "CreateBuffer failed");

    assert(s_viewportConstantBuffer.Get() != nullptr);

    CreateInfo("Viewport Constant Buffer created");
}

void Borongui::BoronGui_implDX11::UpdateViewportConstantBuffer(GPUVector2 p_size) {
    s_viewportSize = p_size;

    if (s_viewportConstantBuffer.Get() == nullptr) {
        CreateInfo("s_viewportConstantBuffer.Get() == nullptr");
        return;
    }

    D3D11_MAPPED_SUBRESOURCE mapped{};
    
    BGE_ASSERT_HRESULT(s_boronGuiNeeds.dx11.deviceContext->Map(
        s_viewportConstantBuffer.Get(),
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mapped
    ), "Failed to map Viewport Constant Buffer");

    memcpy(mapped.pData, &p_size, sizeof(GPUVector2));

    s_boronGuiNeeds.dx11.deviceContext->Unmap(s_viewportConstantBuffer.Get(), 0);

    ID3D11Buffer* buffer = s_viewportConstantBuffer.Get();

    s_boronGuiNeeds.dx11.deviceContext->VSSetConstantBuffers(0, 1, &buffer);
}

void Borongui::BoronGui_implDX11::InitInputLayout() {
    D3D11_INPUT_ELEMENT_DESC layout[] = {
         { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex2d, pos), D3D11_INPUT_PER_VERTEX_DATA, 0},
         { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(Vertex2d, color), D3D11_INPUT_PER_VERTEX_DATA, 0},
         { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex2d, uv), D3D11_INPUT_PER_VERTEX_DATA, 0 },
         { "SIZE", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex2d, size), D3D11_INPUT_PER_VERTEX_DATA, 0},
         { "GUIPOS", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex2d, guiPos),D3D11_INPUT_PER_VERTEX_DATA, 0 },
         { "ROUNDING", 0, DXGI_FORMAT_R32_FLOAT, 0, offsetof(Vertex2d, rounding), D3D11_INPUT_PER_VERTEX_DATA, 0 },
         { "TEXTUREID", 0, DXGI_FORMAT_R32_UINT, 0, offsetof(Vertex2d, textureID), D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };
    
    BGE_ASSERT_HRESULT(
        s_boronGuiNeeds.device.dx11Device->CreateInputLayout(
            layout,
            ARRAYSIZE(layout),
            s_vertexShaderBlob->GetBufferPointer(),
            s_vertexShaderBlob->GetBufferSize(),
            &s_inputLayout
        ), "Failed to create Input Layout"
    );
}

void Borongui::BoronGui_implDX11::InitShaders() {
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob{};

    std::filesystem::path vertexShaderPath = std::filesystem::path(BORONGUI_SHADER_DIR) / "DX11" / "VertexShader.hlsl";
    std::filesystem::path pixelShaderPath = std::filesystem::path(BORONGUI_SHADER_DIR) / "DX11" / "PixelShader.hlsl";

    BGE_ASSERT_HRESULT(D3DCompileFromFile(
        vertexShaderPath.c_str(),
        nullptr,
        D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "main",
        "vs_5_0",
        0,
        0,
        &s_vertexShaderBlob,
        &errorBlob
    ), "Failed to compile vertexShader");

    BGE_ASSERT_HRESULT(D3DCompileFromFile(
        pixelShaderPath.c_str(),
        nullptr,
        D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "main",
        "ps_5_0",
        0,
        0,
        &s_pixelShaderBlob,
        &errorBlob
    ),"Failed to compile pixerShader");

    BGE_ASSERT_HRESULT(
        s_boronGuiNeeds.device.dx11Device->CreateVertexShader(
            s_vertexShaderBlob->GetBufferPointer(),
            s_vertexShaderBlob->GetBufferSize(),
            nullptr,
            &s_vertexShader
        ), "Failed to create vertexShader!"
    );

    CreateInfo("VertexShader compiled successfully!");

    BGE_ASSERT_HRESULT(
        s_boronGuiNeeds.device.dx11Device->CreatePixelShader(
            s_pixelShaderBlob->GetBufferPointer(),
            s_pixelShaderBlob->GetBufferSize(),
            nullptr,
            &s_pixelShader
        ), "Failed to create pixelShader!"
    );

    CreateInfo("PixelShader compiled successfully!");
}

void Borongui::BoronGui_implDX11::CreateBlendState() {
    D3D11_BLEND_DESC desc{};
    desc.RenderTarget[0].BlendEnable = TRUE;

    desc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    desc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;

    desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;

    desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    desc.AlphaToCoverageEnable = FALSE;
    desc.IndependentBlendEnable = FALSE;

    BGE_ASSERT_HRESULT(
        s_boronGuiNeeds.device.dx11Device->CreateBlendState(
            &desc, &s_blendState
        ), "Failed to create BlendState"
    );
}

void Borongui::BoronGui_implDX11::CreateRasterizerState() {
    D3D11_RASTERIZER_DESC rasterizerDesc{};

    rasterizerDesc.CullMode = D3D11_CULL_NONE;
    rasterizerDesc.FillMode = D3D11_FILL_SOLID;
    rasterizerDesc.ScissorEnable = false;
    rasterizerDesc.DepthClipEnable = true;

    BGE_ASSERT_HRESULT(s_boronGuiNeeds.device.dx11Device->CreateRasterizerState(&rasterizerDesc, &s_rasterizerState), "Failed to create Rasterizer State");
}

void Borongui::BoronGui_implDX11::InitGraphics() {
    D3D11_BUFFER_DESC vertexBufferDesc{};

    vertexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    vertexBufferDesc.ByteWidth = sizeof(Vertex2d) * 1000;
    vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vertexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    BGE_ASSERT_HRESULT(s_boronGuiNeeds.device.dx11Device->CreateBuffer(&vertexBufferDesc, nullptr, &s_vertexBuffer), "Failed to create vertexBuffer");

    D3D11_BUFFER_DESC indexBufferDesc{};

    indexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    indexBufferDesc.ByteWidth = sizeof(uint32_t) * 1000; //Gotta make it auto resize itself 1000 indices is too low
    indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    indexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    BGE_ASSERT_HRESULT(s_boronGuiNeeds.device.dx11Device->CreateBuffer(&indexBufferDesc, nullptr, &s_indexBuffer), "Failed to create indexBuffer");

    CreateInfo("BoronGui DX11 graphics init");
}

void Borongui::BoronGui_implDX11::SetBoronGuiNeeds(Borongui::BoronGuiNeedsStruct& p_boronGuiNeeds) {
	s_boronGuiNeeds = p_boronGuiNeeds;
}

Borongui::BoronGuiNeedsStruct& Borongui::BoronGui_implDX11::getBoronGuiNeeds() {
    return s_boronGuiNeeds;
}

void Borongui::BoronGui_implDX11::UpdatePerFrameOBJ(Borongui::PerFrameStruct& p_perFrameStuct) {}

void Borongui::BoronGui_implDX11::SetScissorRect(const BML::Vec2& p_pos, const BML::Vec2& p_size) {
    D3D11_RECT rect{};

    rect.left = static_cast<LONG>(p_pos.x());
    rect.top = static_cast<LONG>(p_pos.y());
    rect.right = static_cast<LONG>(p_pos.x() + p_size.x());
    rect.bottom = static_cast<LONG>(p_pos.y() + p_size.y());

    s_boronGuiNeeds.dx11.deviceContext->RSSetScissorRects(1, &rect);
}

void Borongui::BoronGui_implDX11::ReSizeViewport(GPUVector2 p_newSize) {
    D3D11_VIEWPORT viewport{};

    viewport.TopLeftX = 0.0f;
    viewport.TopLeftY = 0.0f;
    viewport.Width = p_newSize.x;
    viewport.Height = p_newSize.y;
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;

    s_boronGuiNeeds.dx11.deviceContext->RSSetViewports(1, &viewport);

    UpdateViewportConstantBuffer(p_newSize);
}

void Borongui::BoronGui_implDX11::UploadBatch(const std::vector<Vertex2d>& p_vertices, const std::vector<uint32_t>& p_indices) {
    s_indexCount = 0;
    s_textures.clear();

    D3D11_MAPPED_SUBRESOURCE mappedVertex{};
    D3D11_MAPPED_SUBRESOURCE mappedIndex{};

    if (p_vertices.empty()) {
        return;
    }
    
    if (p_indices.empty()) {
        return;
    }

    if (p_vertices.size() > 1000) {
        return;
    }

    if (p_indices.size() > 1000) {
        return;
    }

    BGE_ASSERT_HRESULT(s_boronGuiNeeds.dx11.deviceContext->Map(
        s_vertexBuffer.Get(),
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mappedVertex
    ), "Failed to map Vertex Buffer!");

    memcpy(mappedVertex.pData, p_vertices.data(), p_vertices.size() * sizeof(Vertex2d));

    s_boronGuiNeeds.dx11.deviceContext->Unmap(s_vertexBuffer.Get(), 0);

    BGE_ASSERT_HRESULT(s_boronGuiNeeds.dx11.deviceContext->Map(
        s_indexBuffer.Get(),
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mappedIndex
    ), "Failed to map Index Buffer!");

    memcpy(mappedIndex.pData, p_indices.data(), p_indices.size() * sizeof(uint32_t));

    s_boronGuiNeeds.dx11.deviceContext->Unmap(s_indexBuffer.Get(), 0);

    s_indexCount = static_cast<UINT>(p_indices.size());

    for (const Texture& texture : GuiTextureManager::getTextures()) {
        s_textures.push_back(texture.GetSRV());
    }
}


void Borongui::BoronGui_implDX11::CreateDepthStencilState() {
    D3D11_DEPTH_STENCIL_DESC desc{};

    desc.DepthEnable = FALSE;
    desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    desc.DepthFunc = D3D11_COMPARISON_ALWAYS;

    desc.StencilEnable = FALSE;

    BGE_ASSERT_HRESULT(
        s_boronGuiNeeds.device.dx11Device->CreateDepthStencilState(
            &desc,
            &s_depthStencilState
        ), "Failed to create BoronGui DepthStencilState"
    );
}

void Borongui::BoronGui_implDX11::DrawBatch() {
    if (s_indexCount == 0) {
        return;
    }

    ID3D11Buffer* vertexBuffer = s_vertexBuffer.Get();

    UINT stride = sizeof(Vertex2d);
    UINT offset = 0;

    ID3D11Buffer* cb = s_viewportConstantBuffer.Get();

    s_boronGuiNeeds.dx11.deviceContext->OMSetDepthStencilState(s_depthStencilState.Get(), 0);

    s_boronGuiNeeds.dx11.deviceContext->PSSetSamplers(0, 1, s_samplerState.GetAddressOf());

    s_boronGuiNeeds.dx11.deviceContext->PSSetShaderResources(0, static_cast<UINT>(s_textures.size()), s_textures.data()->GetAddressOf());

    s_boronGuiNeeds.dx11.deviceContext->VSSetConstantBuffers(0, 1, &cb);

    s_boronGuiNeeds.dx11.deviceContext->RSSetState(s_rasterizerState.Get());

    s_boronGuiNeeds.dx11.deviceContext->OMSetBlendState(s_blendState.Get(), nullptr, 0xFFFFFFFF);

    s_boronGuiNeeds.dx11.deviceContext->IASetInputLayout(s_inputLayout.Get());
    s_boronGuiNeeds.dx11.deviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
    s_boronGuiNeeds.dx11.deviceContext->IASetIndexBuffer(s_indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);

    s_boronGuiNeeds.dx11.deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    s_boronGuiNeeds.dx11.deviceContext->VSSetShader(s_vertexShader.Get(), nullptr, 0);
    s_boronGuiNeeds.dx11.deviceContext->PSSetShader(s_pixelShader.Get(), nullptr, 0);

    s_boronGuiNeeds.dx11.deviceContext->DrawIndexed(s_indexCount, 0, 0);

    ID3D11ShaderResourceView* nullSRV = nullptr;
    std::vector<ID3D11ShaderResourceView*> nullTextures{ s_textures.size(), nullptr };

    s_boronGuiNeeds.dx11.deviceContext->PSSetShaderResources(0, static_cast<UINT>(nullTextures.size()), nullTextures.data());

    ID3D11Buffer* nullCB = nullptr;
    s_boronGuiNeeds.dx11.deviceContext->VSSetConstantBuffers(0, 1, &nullCB);

    s_boronGuiNeeds.dx11.deviceContext->VSSetShader(nullptr, nullptr, 0);
    s_boronGuiNeeds.dx11.deviceContext->PSSetShader(nullptr, nullptr, 0);
}

void Borongui::BoronGui_implDX11::Destroy() {
    s_textures.clear();

    s_vertexShader.Reset();
    s_pixelShader.Reset();

    s_boronGuiNeeds = {};
    s_viewportSize = {};

    s_indexCount = 0;

    s_vertexBuffer.Reset();
    s_indexBuffer.Reset();

    s_inputLayout.Reset();

    s_vertexShaderBlob.Reset();
    s_pixelShaderBlob.Reset();

    s_blendState.Reset();
    s_rasterizerState.Reset();
    s_viewportConstantBuffer.Reset();
    s_samplerState.Reset();

    CreateInfo("Destroy called succelsfully");
}