#include "Dx11Renderer.h"
#include "GLOBALS.h"

#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"d3dcompiler.lib")

#include "Texture.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <stdexcept>

#include "Components.h"
#include "BoronGui.h"

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include "Mesh/Mesh.h"

using namespace DirectX;
using Microsoft::WRL::ComPtr;

struct LightingCB {
    BML::Vector3 lightpos{};
    float brightness{};
    BML::Vector3 worldPos{};
    float lightRange{};
};

bool Dx11Renderer::Init(GLFWwindow* p_window) {
    float aspectX = screen_width;
    float aspectY = screen_height;

    float aspect = aspectX / aspectY;

    m_camera.SetProjectionValues(FOV, aspect, ZNEAR, ZFAR);
    HWND hwnd = glfwGetWin32Window(p_window);

    CreateDeviceAndSwapChain(aspectX, aspectY, hwnd);
    CreateViewport(aspectX, aspectY);
    CreateDepthStencil(aspectX, aspectY);
    CreateRenderTarget();
    m_context->OMSetRenderTargets(1, m_target.GetAddressOf(), m_depthStencilView.Get());

    CreateConstantBuffers();
    CreateShadowResources();

    D3D11_RASTERIZER_DESC defaultRasterDesc = {};
    defaultRasterDesc.FillMode = D3D11_FILL_SOLID;
    defaultRasterDesc.CullMode = D3D11_CULL_BACK;
    defaultRasterDesc.FrontCounterClockwise = FALSE;
    defaultRasterDesc.DepthClipEnable = TRUE;

    BGE_ASSERT_HRESULT(m_device->CreateRasterizerState(&defaultRasterDesc, &m_defaultRasterizer), "Failed to create default rasterizer");
    m_context->RSSetState(m_defaultRasterizer.Get());

    CompileShaders();

    //Sampler
    D3D11_SAMPLER_DESC samp = {};
    samp.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samp.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    samp.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    samp.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    samp.MaxLOD = D3D11_FLOAT32_MAX;
    m_device->CreateSamplerState(&samp, &m_sampler);

    // Shadow sampler
    D3D11_SAMPLER_DESC shadowSamp = {};
    shadowSamp.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
    shadowSamp.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
    shadowSamp.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
    shadowSamp.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
    shadowSamp.BorderColor[0] = 1.0f;
    shadowSamp.BorderColor[1] = 1.0f;
    shadowSamp.BorderColor[2] = 1.0f;
    shadowSamp.BorderColor[3] = 1.0f;
    shadowSamp.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
    shadowSamp.MaxLOD = D3D11_FLOAT32_MAX;

    BGE_ASSERT_HRESULT(m_device->CreateSamplerState(&shadowSamp, &m_shadowSampler), "Failed to create Samplerstate");

    return true;
}

void Dx11Renderer::CreateShadowResources() {
    D3D11_TEXTURE2D_DESC shadowDesc = {};

    shadowDesc.Width = SHADOW_MAP_SIZE;
    shadowDesc.Height = SHADOW_MAP_SIZE;
    shadowDesc.MipLevels = 1;
    shadowDesc.ArraySize = 1;
    shadowDesc.Format = DXGI_FORMAT_R24G8_TYPELESS;
    shadowDesc.SampleDesc.Count = 1;
    shadowDesc.Usage = D3D11_USAGE_DEFAULT;
    shadowDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;

    BGE_ASSERT_HRESULT(m_device->CreateTexture2D(&shadowDesc, nullptr, &m_shadowMap), "Failed to create shadowmap texture");

    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
    dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    dsvDesc.Texture2D.MipSlice = 0;

    BGE_ASSERT_HRESULT(m_device->CreateDepthStencilView(m_shadowMap.Get(), &dsvDesc, &m_shadowDSV), "");

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};

    srvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;

    BGE_ASSERT_HRESULT(m_device->CreateShaderResourceView(m_shadowMap.Get(), &srvDesc, &m_shadowSRV), "");

    D3D11_RASTERIZER_DESC rasterDesc{};

    rasterDesc.FillMode = D3D11_FILL_SOLID;
    rasterDesc.CullMode = D3D11_CULL_BACK;
    rasterDesc.DepthBias = 1000;
    rasterDesc.DepthBiasClamp = 0.0f;
    rasterDesc.SlopeScaledDepthBias = 1.0f;
    rasterDesc.DepthClipEnable = TRUE;

    BGE_ASSERT_HRESULT(m_device->CreateRasterizerState(&rasterDesc, &m_shadowRasterizer), "Failed to create shadow rasterizer");

    D3D11_BUFFER_DESC cbd{};

    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.ByteWidth = sizeof(ShadowCB);
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    BGE_ASSERT_HRESULT(m_device->CreateBuffer(&cbd, nullptr, &m_shadowCB), "Failed to create shadow constant buffer");
}

void Dx11Renderer::setShadowMapToShader() {
    ID3D11ShaderResourceView* shadowSRV = m_shadowSRV.Get();
    m_context->PSSetShaderResources(2, 1, &shadowSRV);

    ID3D11SamplerState* shadowSampler = m_shadowSampler.Get();
    m_context->PSSetSamplers(1, 1, &shadowSampler);
}

void Dx11Renderer::RenderShadowMap(ECS& p_ecs) {
    XMVECTOR lightPosition = XMLoadFloat3(&m_lightpos);
    XMVECTOR lightTarget = XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f);
    XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    XMMATRIX lightView = XMMatrixLookAtLH(lightPosition, lightTarget, up);
    XMMATRIX lightProj = XMMatrixOrthographicLH(
        40.0f,
        40.0f,
        0.1f,
        70.0f
    );

    XMMATRIX lightViewProj = lightView * lightProj;

    ShadowCB scb = {};
    scb.lightViewProj = XMMatrixTranspose(lightViewProj);
    XMStoreFloat3(&scb.lightPos, lightPosition);

    D3D11_MAPPED_SUBRESOURCE msr;
    m_context->Map(m_shadowCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    memcpy(msr.pData, &scb, sizeof(scb));
    m_context->Unmap(m_shadowCB.Get(), 0);

    ID3D11ShaderResourceView* nullSRV = nullptr;
    m_context->PSSetShaderResources(2, 1, &nullSRV);

    //old
    ID3D11RenderTargetView* oldRTV = nullptr;
    ID3D11DepthStencilView* oldDSV = nullptr;
    m_context->OMGetRenderTargets(1, &oldRTV, &oldDSV);

    ID3D11RasterizerState* oldRasterizer = nullptr;
    m_context->RSGetState(&oldRasterizer);

    ID3D11VertexShader* oldVS = nullptr;
    ID3D11PixelShader* oldPS = nullptr;
    ID3D11ClassInstance* oldVSInstances = nullptr;
    ID3D11ClassInstance* oldPSInstances = nullptr;
    UINT oldVSNumInstances = 0;
    UINT oldPSNumInstances = 0;
    m_context->VSGetShader(&oldVS, &oldVSInstances, &oldVSNumInstances);
    m_context->PSGetShader(&oldPS, nullptr, &oldPSNumInstances);

    D3D11_VIEWPORT oldViewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    UINT numViewports = 1;
    m_context->RSGetViewports(&numViewports, oldViewports);

    //ShadowRendering Settings
    D3D11_VIEWPORT shadowVP = {};

    shadowVP.Width = static_cast<float>(SHADOW_MAP_SIZE);
    shadowVP.Height = static_cast<float>(SHADOW_MAP_SIZE);
    shadowVP.MinDepth = 0.0f;
    shadowVP.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &shadowVP);
    m_context->RSSetState(m_shadowRasterizer.Get());

    m_context->OMSetRenderTargets(0, nullptr, m_shadowDSV.Get());
    m_context->ClearDepthStencilView(m_shadowDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);

    m_context->VSSetShader(m_VS.Get(), nullptr, 0);
    m_context->PSSetShader(nullptr, nullptr, 0);

    m_context->VSSetConstantBuffers(1, 1, m_shadowCB.GetAddressOf());

    m_context->IASetInputLayout(m_layout.Get());
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    p_ecs.Each<ObjectComponent, TransformComponent>(
        [&](EntityECS entity, ObjectComponent& objectComponent, TransformComponent& transformComponent)
        {
            if (objectComponent.canDraw) {
                const Mesh* mesh = objectComponent.OBJmesh.get();

                if (!mesh) {
                    CreateError("Object has no mesh?!?");
                    return;
                }

                XMMATRIX scale = XMMatrixScaling(transformComponent.transform.Size.x(), transformComponent.transform.Size.y(), transformComponent.transform.Size.z());
                XMMATRIX rotation = XMMatrixRotationRollPitchYaw(
                    transformComponent.transform.Orientation.x(), transformComponent.transform.Orientation.y(), transformComponent.transform.Orientation.z()
                );
                XMMATRIX translation = XMMatrixTranslation(transformComponent.transform.Position.x(), transformComponent.transform.Position.y(), transformComponent.transform.Position.z());
                XMMATRIX world = scale * rotation * translation;

                XMMATRIX lightViewProj = XMMatrixTranspose(world * lightView * lightProj);

                ConstantBuffer cb = {};
                cb.worldViewProj = lightViewProj;
                cb.world = XMMatrixTranspose(world);
                cb.cubeColor = XMFLOAT3(1.0f, 1.0f, 1.0f);

                D3D11_MAPPED_SUBRESOURCE msrVS;
                m_context->Map(m_constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &msrVS);

                memcpy(msrVS.pData, &cb, sizeof(cb));

                m_context->Unmap(m_constantBuffer.Get(), 0);

                m_context->VSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
                m_context->VSSetConstantBuffers(1, 1, m_shadowCB.GetAddressOf());

                MeshDrawStruct meshDrawStruct{};
                meshDrawStruct.dx11.ctx = m_context.Get();
                mesh->Draw(meshDrawStruct);
            }
        }
    );

    m_context->RSSetState(oldRasterizer);
    if (oldRasterizer) {
        oldRasterizer->Release();
    }

    m_context->RSSetViewports(numViewports, oldViewports);

    m_context->VSSetShader(oldVS, &oldVSInstances, oldVSNumInstances);
    m_context->PSGetShader(&oldPS, &oldPSInstances, &oldPSNumInstances);

    if (oldVS) {
        oldVS->Release();
    }

    if (oldPS) {
        oldPS->Release();
    }

    if (oldRTV) {
        m_context->OMSetRenderTargets(1, &oldRTV, oldDSV);
        oldRTV->Release();
    }

    if (oldDSV) {
        oldDSV->Release();
    }
}

void Dx11Renderer::setRenderTargetToBackBuffer() {
    m_context->OMSetRenderTargets(1, m_target.GetAddressOf(), nullptr);

    D3D11_VIEWPORT vp{ 0, 0, (float)screen_width, (float)screen_height, 0.0f, 1.0f };
    m_context->RSSetViewports(1, &vp);
}

void Dx11Renderer::setRenderTargetToScene() {
    if (!m_sceneRTV || !m_sceneDepthStencilView) return;

    m_context->OMSetRenderTargets(1, m_sceneRTV.GetAddressOf(), m_sceneDepthStencilView.Get());

    D3D11_VIEWPORT vp{ 0, 0, (float)viewport_width, (float)viewport_height, 0.0f, 1.0f };
    m_context->RSSetViewports(1, &vp);
}

void Dx11Renderer::CreateDeviceAndSwapChain(const int& p_width, const int& p_height, HWND p_hWnd) {
    DXGI_SWAP_CHAIN_DESC scd = {};

    scd.BufferDesc.Width = p_width;
    scd.BufferDesc.Height = p_height;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    scd.BufferDesc.RefreshRate.Numerator = 60;
    scd.BufferDesc.RefreshRate.Denominator = 1;
    scd.SampleDesc.Count = 1;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.BufferCount = 1;
    scd.OutputWindow = p_hWnd;
    scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    scd.Flags = 0;

    UINT createDeviceFlags = 0;

    #ifdef _DEBUG
        createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
    #endif

    D3D_FEATURE_LEVEL featureLevels[] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0
    };

    D3D_FEATURE_LEVEL selectedFeatureLevel;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        createDeviceFlags,
        featureLevels,
        ARRAYSIZE(featureLevels),
        D3D11_SDK_VERSION,
        &scd,
        &m_swap,
        &m_device,
        &selectedFeatureLevel,
        &m_context
    );

    if (FAILED(hr)) {
        CreateError("DX11 creation failed: " + std::to_string(hr));
    }

    if (!m_device || !m_context || !m_swap) {
        CreateError("DX11 returned nullptr");
    }

    if (FAILED(hr)) {
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_HARDWARE,
            nullptr,
            0,
            featureLevels,
            ARRAYSIZE(featureLevels),
            D3D11_SDK_VERSION,
            &scd,
            &m_swap,
            &m_device,
            &selectedFeatureLevel,
            &m_context
        );

        BGE_ASSERT_HRESULT(hr,"Failed to create D3D11 device and context");
    }
}

void Dx11Renderer::CreateViewport(const int& p_width, int p_height) {
    D3D11_VIEWPORT vp = {};

    vp.Width = static_cast<float>(p_width);
    vp.Height = static_cast<float>(p_height);

    vp.TopLeftX = (static_cast<float>(p_width) - vp.Width) / 2.0f;
    vp.TopLeftY = (static_cast<float>(p_height) - vp.Height) / 2.0f;

    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;

    m_context->RSSetViewports(1, &vp);
}

void Dx11Renderer::CreateDepthStencil(const int& p_width, int p_height) {
    D3D11_TEXTURE2D_DESC depthDesc = {};

    depthDesc.Width = p_width;
    depthDesc.Height = p_height;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.SampleDesc.Quality = 0;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    ComPtr<ID3D11Texture2D> depthStencil;

    BGE_ASSERT_HRESULT(m_device->CreateTexture2D(&depthDesc, nullptr, &depthStencil), "Failed to create depth stencil texture");

    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
    dsvDesc.Format = depthDesc.Format;
    dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    dsvDesc.Texture2D.MipSlice = 0;

    BGE_ASSERT_HRESULT(m_device->CreateDepthStencilView(depthStencil.Get(), &dsvDesc, &m_depthStencilView),"Failed to create depth stencil view");

    D3D11_DEPTH_STENCIL_DESC dsDesc = {};
    dsDesc.DepthEnable = TRUE;
    dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    dsDesc.DepthFunc = D3D11_COMPARISON_LESS;

    BGE_ASSERT_HRESULT(m_device->CreateDepthStencilState(&dsDesc, &m_depthStencilState), "Failed to create depth stencil state");

    m_context->OMSetDepthStencilState(m_depthStencilState.Get(), 1);
}

void Dx11Renderer::CreateRenderTarget() {
    ComPtr<ID3D11Texture2D> backBuffer{};

    BGE_ASSERT_HRESULT(m_swap->GetBuffer(0, __uuidof(ID3D11Texture2D), &backBuffer), "Failed to get back buffer");

    BGE_ASSERT_HRESULT(m_device->CreateRenderTargetView(backBuffer.Get(), nullptr, &m_target), "Failed to create render target view");
}

void Dx11Renderer::CreateConstantBuffers() {
    D3D11_BUFFER_DESC cbd = {};

    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.ByteWidth = sizeof(ConstantBuffer);
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    cbd.MiscFlags = 0;
    cbd.StructureByteStride = 0;

    BGE_ASSERT_HRESULT(m_device->CreateBuffer(&cbd, nullptr, &m_constantBuffer), "Failed to create constant buffer");

    // PS Color buffer (b0)
    D3D11_BUFFER_DESC pcbd = {};

    pcbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    pcbd.ByteWidth = sizeof(PixelConstantBuffer);
    pcbd.Usage = D3D11_USAGE_DYNAMIC;
    pcbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    pcbd.MiscFlags = 0;
    pcbd.StructureByteStride = 0;

    BGE_ASSERT_HRESULT(m_device->CreateBuffer(&pcbd, nullptr, &m_colorBuffer), "Failed to create pixel constant buffer");

    D3D11_BUFFER_DESC lcbd = {};

    lcbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    lcbd.ByteWidth = sizeof(LightingCB);
    lcbd.Usage = D3D11_USAGE_DYNAMIC;
    lcbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    lcbd.MiscFlags = 0;
    lcbd.StructureByteStride = 0;

    BGE_ASSERT_HRESULT(m_device->CreateBuffer(&lcbd, nullptr, &m_lightingBuffer), "Failed to create lighting constant buffer");
}

void Dx11Renderer::CompileShaders() {
    ComPtr<ID3DBlob> vsBlob{};
    ComPtr<ID3DBlob> psBlob{};
    ComPtr<ID3DBlob> psTextureBlob{};
    ComPtr<ID3DBlob> errorBlob{};

    HRESULT hr = D3DCompileFromFile(
        L"VertexShader.hlsl",
        nullptr,
        nullptr,
        "main",
        "vs_5_0",
        0,
        0,
        &vsBlob,
        nullptr
    );

    if (FAILED(hr)) {
        hr = D3DCompileFromFile(
            L"VertexShader.hlsl",
            nullptr,
            nullptr,
            "main",
            "vs_5_0",
            0,
            0,
            &vsBlob,
            nullptr
        );
    }

    BGE_ASSERT_HRESULT(hr, "Failed to compile Vertex shader");
    BGE_ASSERT_HRESULT(m_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &m_VS), "Failed to create Vertex shader");

    hr = D3DCompileFromFile(
        L"PixelShaderTexture.hlsl",
        nullptr,
        nullptr,
        "main",
        "ps_5_0",
        0,
        0,
        &psTextureBlob,
        &errorBlob
    );

    bool textureShaderExists = SUCCEEDED(hr);

    if (textureShaderExists) {
        hr = m_device->CreatePixelShader(psTextureBlob->GetBufferPointer(), psTextureBlob->GetBufferSize(), nullptr, &m_PSTexture);
        if (FAILED(hr)) textureShaderExists = false;
    }

    hr = D3DCompileFromFile(
        L"PixelShader.hlsl",
        nullptr,
        nullptr,
        "main",
        "ps_5_0",
        D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION,
        0,
        &psBlob,
        &errorBlob
    );

    if (FAILED(hr)) {
        hr = D3DCompileFromFile(
            L"PixelShader.hlsl",
            nullptr,
            nullptr,
            "main",
            "ps_5_0",
            0,
            0,
            &psBlob,
            nullptr
        );
    }
    BGE_ASSERT_HRESULT(hr, "Failed to compile pixel shader");

    BGE_ASSERT_HRESULT(m_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &m_PSNoTexture), "Failed to create pixel shader");

    m_PS = m_PSNoTexture;

    if (textureShaderExists) {
        hr = m_device->CreatePixelShader(
            psTextureBlob->GetBufferPointer(),
            psTextureBlob->GetBufferSize(),
            nullptr,
            &m_PSTexture
        );
        if (FAILED(hr)) {
            textureShaderExists = false;
        }
    }

    D3D11_INPUT_ELEMENT_DESC ied[] = {
        { "POSITION",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",      0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL",     0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD",   0, DXGI_FORMAT_R32G32_FLOAT,    0, 36, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BRIGHTNESS", 0, DXGI_FORMAT_R32_FLOAT,       0, 44, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };

    BGE_ASSERT_HRESULT(m_device->CreateInputLayout(ied, ARRAYSIZE(ied), vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &m_layout), "Failed to create input layout");
}

void Dx11Renderer::ReSizeWindow(int p_width, int p_height, Window* p_window) {
    if (!m_swap) {
        CreateError("Swap is nullptr");
        return;
    }

    HWND hwnd = glfwGetWin32Window(p_window->getWindow());

    m_target.Reset();
    m_depthStencilView.Reset();
    m_context->ClearState();
    m_context->Flush();

    HRESULT hr = m_swap->ResizeBuffers(0, p_width, p_height, DXGI_FORMAT_UNKNOWN, 0);
    if (FAILED(hr)) {
        CreateDeviceAndSwapChain(p_width, p_height, hwnd);
        CreateRenderTarget();
    }
    else {
        CreateRenderTarget();
    }

    CreateViewport(p_width, p_height);
    CreateDepthStencil(p_width, p_height);
    m_context->OMSetRenderTargets(1, m_target.GetAddressOf(), m_depthStencilView.Get());

    float aspect = static_cast<float>(p_width) / static_cast<float>(p_height);

    m_camera.SetProjectionValues(FOV, aspect, ZNEAR, ZFAR);
}

void Dx11Renderer::CreateSceneDepthStencil(int p_width, int p_height) {
    m_sceneDepthStencil.Reset();
    m_sceneDepthStencilView.Reset();

    D3D11_TEXTURE2D_DESC desc = {};

    desc.Width = static_cast<UINT>(p_width);
    desc.Height = static_cast<UINT>(p_height);
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    BGE_ASSERT_HRESULT(m_device->CreateTexture2D(&desc, nullptr, &m_sceneDepthStencil), "Failed to create scene depth stencil");

    BGE_ASSERT_HRESULT(m_device->CreateDepthStencilView(m_sceneDepthStencil.Get(), nullptr, &m_sceneDepthStencilView), "Failed to create scene depthStencilView");
}

void Dx11Renderer::ReSizeViewport(int p_width, int p_height) {
    if (!m_context || !m_device || p_width <= 0 || p_height <= 0) {
        CreateError("!context or !device or width = 0 or height = 0");
        return;
    }

    m_sceneRTV.Reset();
    m_sceneSRV.Reset();
    m_sceneTexture.Reset();
    m_sceneDepthStencil.Reset();
    m_sceneDepthStencilView.Reset();

    CreateSceneResources(p_width, p_height);
    CreateSceneDepthStencil(p_width, p_height);

    if (!m_viewportTexture) {
        m_viewportTexture = std::make_unique<Texture>();
    }

    m_viewportTexture->SetSRV(m_sceneSRV.Get());

    D3D11_VIEWPORT vp = {};
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    vp.Width = static_cast<FLOAT>(p_width);
    vp.Height = static_cast<FLOAT>(p_height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;

    m_context->RSSetViewports(1, &vp);

    float aspect = static_cast<float>(p_width) / static_cast<float>(p_height);
    
    m_camera.SetProjectionValues(FOV, aspect, ZNEAR, ZFAR);
}

void Dx11Renderer::CleanUp() {
}

void Dx11Renderer::CreateSceneResources(int p_width, int p_height) {
    D3D11_TEXTURE2D_DESC td = {};

    td.Width = p_width;
    td.Height = p_height;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

    m_device->CreateTexture2D(&td, nullptr, &m_sceneTexture);
    m_device->CreateRenderTargetView(m_sceneTexture.Get(), nullptr, &m_sceneRTV);
    m_device->CreateShaderResourceView(m_sceneTexture.Get(), nullptr, &m_sceneSRV);
}

ID3D11ShaderResourceView* Dx11Renderer::getSceneSRV() {
    return m_sceneSRV.Get();
}

ID3D11RenderTargetView* Dx11Renderer::getBackBufferRTV() {
    return m_target.Get();
}

ID3D11RenderTargetView* Dx11Renderer::getMainTarget() {
    return m_target.Get();
}

IDXGISwapChain* Dx11Renderer::getSwapchain() {
    return m_swap.Get();
}

ID3D11DepthStencilView* Dx11Renderer::getDepthStencil() {
    return m_depthStencilView.Get();
}

Texture* Dx11Renderer::getViewport() {
    return m_viewportTexture.get();
}

Dx11Renderer::Dx11Renderer() {
}

Dx11Renderer::~Dx11Renderer() {
}

Camera& Dx11Renderer::getCamera() {
    return m_camera;
}

ID3D11Device* Dx11Renderer::getDevice() {
    return m_device.Get();
}

ID3D11DeviceContext* Dx11Renderer::getContext() {
    return m_context.Get();
}

void Dx11Renderer::EndFrame() {
    if (!m_swap) {
        return;
    }

    BGE_ASSERT_HRESULT(m_swap->Present(g_vSync, 0), "DirectX11 device lost");
}

void Dx11Renderer::DrawFrame(float p_deltaTime, ECS& p_ecs) {
    m_context->OMSetDepthStencilState(m_depthStencilState.Get(), 0);

    ID3D11RasterizerState* rasterizerState = nullptr;
    m_context->RSGetState(&rasterizerState);

    if (rasterizerState != m_defaultRasterizer.Get()) {
        m_context->RSSetState(m_defaultRasterizer.Get());
    }

    if (rasterizerState) {
        rasterizerState->Release();
    }

    static int counter = 0;
    counter++;

    if (counter >= SHADOW_MAP_UPDATE_INTERVAL) {
        counter = 0;
        RenderShadowMap(p_ecs);
    }

    setShadowMapToShader();

    #if INEDITOR == 1
        D3D11_VIEWPORT vp{};
        vp.TopLeftX = 0.0f;
        vp.TopLeftY = 0.0f;
        vp.Width = static_cast<float>(viewport_width);
        vp.Height = static_cast<float>(viewport_height);
        vp.MinDepth = 0.0f;
        vp.MaxDepth = 1.0f;

        m_context->RSSetViewports(1, &vp);

        setRenderTargetToScene();
    #endif

    const float lightSpeed = 0.1f;
    m_lightAngle += lightSpeed * p_deltaTime;

    if (m_lightAngle >= DOUBLE_PI) {
        m_lightAngle -= DOUBLE_PI;
    }

    LightingCB lcb = {};
    lcb.lightpos = BML::Vector3(m_lightpos.x, m_lightpos.y, m_lightpos.z);
    lcb.lightRange = 20.0f;

    // Camera Matrix
    BML::Matrix4x4 mat = m_camera.getViewMatrix();
    BML::Matrix4x4 projMat = m_camera.getProjectionMatrix();

    XMMATRIX proj = XMLoadFloat4x4(reinterpret_cast<const XMFLOAT4X4*>(projMat.data_ptr()));
    XMMATRIX view = XMLoadFloat4x4(reinterpret_cast<const XMFLOAT4X4*>(mat.transposed().data_ptr()));

    m_context->VSSetShader(m_VS.Get(), nullptr, 0);
    m_context->PSSetShader(m_PSNoTexture.Get(), nullptr, 0);
    
    float aspect{};

    #if INEDITOR == 1
        aspect = static_cast<float>(viewport_width) / static_cast<float>(viewport_height);
    #endif

    #if INEDITOR == 0
        aspect = static_cast<float>(screen_width) / static_cast<float>(screen_height);
    #endif

    FRUSTRUM.createFrustumFromCamera(m_camera, aspect, FOVY, ZNEAR, ZFAR);

    p_ecs.Each<TextureComponent, ObjectComponent, TransformComponent, ColorComponent>(
        [&](EntityECS entity, TextureComponent& textureComponent, ObjectComponent& objectComponent, TransformComponent& transformComponent, ColorComponent& colorComponent) {
            CubeVolume cubeVolume = {};

            cubeVolume.m_pos = transformComponent.transform.Position;
            cubeVolume.m_size = transformComponent.transform.Size * 3;

            if (!FRUSTRUM.intersects(cubeVolume)) {
                return true;
            }

            ID3D11PixelShader* selectedPS = m_PSNoTexture.Get();

            Texture* tex = textureComponent.texture;

            const bool& hasTexture = tex->IsLoaded();

            if (hasTexture) {
                ID3D11ShaderResourceView* srv = tex->getSRV();

                m_context->PSSetShader(m_PSTexture.Get(), nullptr, 0);
                m_context->PSSetShaderResources(0, 1, &srv);
            }
            else {
                m_context->PSSetShader(m_PSNoTexture.Get(), nullptr, 0);
                ID3D11ShaderResourceView* nullSRV = nullptr;
                m_context->PSSetShaderResources(0, 1, &nullSRV);
            }

            ID3D11SamplerState* samplers[] = { m_sampler.Get(), m_shadowSampler.Get() };
            m_context->PSSetSamplers(0, 2, samplers);

            if (objectComponent.canDraw) {
                const Mesh* mesh = objectComponent.OBJmesh.get();
                BML::Vector3 Orientation = transformComponent.transform.Orientation;
                BML::Vector3& pos = transformComponent.transform.Position;
                BML::Vector3& size = transformComponent.transform.Size;
                BML::Int3 color = colorComponent.color;
                float Brightness = 1.0f;

                // Matrix 
                XMMATRIX scale = XMMatrixScaling(size.x(), size.y(), size.z());
                XMMATRIX rotation = XMMatrixRotationRollPitchYaw(Orientation.x(), Orientation.y(), Orientation.z());
                XMMATRIX translation = XMMatrixTranslation(pos.x(), pos.y(), pos.z());
                XMMATRIX world = scale * rotation * translation;
                XMMATRIX worldViewProj = world * view * proj;

                // VS constant buffer
                ConstantBuffer cb = {};

                cb.worldViewProj = XMMatrixTranspose(worldViewProj);
                cb.world = XMMatrixTranspose(world);
                cb.cubeColor = XMFLOAT3(
                    color.x() / 255.0f,
                    color.y() / 255.0f,
                    color.z() / 255.0f
                );

                D3D11_MAPPED_SUBRESOURCE msrVS;

                BGE_ASSERT_HRESULT(m_context->Map(m_constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &msrVS),"Failed to map VS constant buffer");

                memcpy(msrVS.pData, &cb, sizeof(cb));
                m_context->Unmap(m_constantBuffer.Get(), 0);

                // PS Color buffer
                PixelConstantBuffer pcb = {};
                pcb.color = XMFLOAT4(color.x() / 255.f, color.y() / 255.f, color.z() / 255.f, 1.0f);

                D3D11_MAPPED_SUBRESOURCE msrColor;
                BGE_ASSERT_HRESULT(m_context->Map(m_colorBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &msrColor), "Failed to map color buffer");

                memcpy(msrColor.pData, &pcb, sizeof(pcb));
                m_context->Unmap(m_colorBuffer.Get(), 0);

                LightingCB lcbPerMesh = lcb;
                lcbPerMesh.worldPos = BML::Vector3(pos.x(), pos.y(), pos.z());
                lcbPerMesh.brightness = Brightness;

                D3D11_MAPPED_SUBRESOURCE msrLighting{};
                BGE_ASSERT_HRESULT(m_context->Map(m_lightingBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &msrLighting),"Failed to map lighting buffer");

                memcpy(msrLighting.pData, &lcbPerMesh, sizeof(lcbPerMesh));

                m_context->Unmap(m_lightingBuffer.Get(), 0);

                m_context->VSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
                m_context->VSSetConstantBuffers(1, 1, m_shadowCB.GetAddressOf());
                m_context->PSSetConstantBuffers(0, 1, m_colorBuffer.GetAddressOf());
                m_context->PSSetConstantBuffers(1, 1, m_lightingBuffer.GetAddressOf());

                m_context->IASetInputLayout(m_layout.Get());
                m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

                MeshDrawStruct meshDrawStruct{};
                meshDrawStruct.dx11.ctx = m_context.Get();
                mesh->Draw(meshDrawStruct);
            }
        }
    );

    setRenderTargetToBackBuffer();
    BoronGui::DrawWidgets();
}

void Dx11Renderer::ClearSceneBuffer(const float& p_red, const float& p_green, const float& p_blue) {
    if (!m_context || !m_sceneRTV || !m_sceneDepthStencilView) {
        return;
    }
    
    const float color[] = { p_red, p_green, p_blue, 1.0f };

    m_context->ClearRenderTargetView(m_sceneRTV.Get(), color);

    m_context->ClearDepthStencilView(m_sceneDepthStencilView.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
}

void Dx11Renderer::ClearBuffer(const float& p_red, const float& p_green, const float& p_blue) {
    if (!m_context || !m_target || !m_depthStencilView) {
        CreateError("context or target or depthStencilView is nullptr");
        return;
    }

    const float color[] = { p_red, p_green, p_blue, 1.0f };

    m_context->ClearRenderTargetView(m_target.Get(), color);
    m_context->ClearDepthStencilView(m_depthStencilView.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
}