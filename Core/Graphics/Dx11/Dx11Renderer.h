#pragma once

#include "IRenderer.h"

#include "GLOBALS.h"
#include "DX11.h"

#include "GraphicsSettings.h"

#include <string>
#include "Camera/Camera.h"

#include "Window/Window.h"

class Texture;

#include "BGE_ASSERTS.h"

#include "ECS.h"

#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <wincodec.h>
#include <d3dcompiler.h>

using namespace DirectX;
using Microsoft::WRL::ComPtr;

struct ConstantBuffer {
    XMMATRIX worldViewProj{};
    XMMATRIX world{};
    XMFLOAT3 cubeColor{};
};

struct PixelConstantBuffer {
    XMFLOAT4 color{};
};

class Dx11Renderer : public IRenderer
{
public:
    bool Init(GLFWwindow* p_window) override;
    void DrawFrame(float p_deltaTime, ECS& p_ecs) override;
    void EndFrame() override;
    void ClearBuffer(const float& p_red, const float& p_green, const float& p_blue) override;
    void CreateSceneResources(int p_width, int p_height) override;
    void ClearSceneBuffer(const float& p_red, const float& p_green, const float& p_blue) override;
    void ReSizeWindow(int p_width, int p_height, Window* p_window) override;
    void ReSizeViewport(int p_width, int p_height) override;
    void CleanUp() override;

    Camera& getCamera() override;

    Texture* getViewport() override;

    void setRenderTargetToScene();
    void setRenderTargetToBackBuffer();

    Dx11Renderer();
    ~Dx11Renderer();

    Dx11Renderer(const Dx11Renderer&) = delete;
    Dx11Renderer& operator=(const Dx11Renderer&) = delete;

    ID3D11Device* getDevice();
    ID3D11DeviceContext* getContext();
    
    void CreateSceneDepthStencil(int p_width, int p_height);

    ID3D11ShaderResourceView* getSceneSRV();
    ID3D11RenderTargetView* getBackBufferRTV();
    ID3D11RenderTargetView* getMainTarget();
    IDXGISwapChain* getSwapchain();
    ID3D11DepthStencilView* getDepthStencil();

    //Shadows
    void setShadowMapToShader();

    void CreateShadowResources();
    void RenderShadowMap(ECS& p_ecs);
private:
    void CreateDeviceAndSwapChain(const int& p_width, const int& p_height, HWND p_hWnd);

    void CreateViewport(const int& p_width, int p_height);
    void CreateDepthStencil(const int& p_width, int p_height);
    void CreateRenderTarget();
    void CreateConstantBuffers();
    void CompileShaders();

    Camera m_camera;

    ComPtr<ID3D11DepthStencilState> m_depthStencilState{};

    ComPtr<ID3D11Device> m_device{};
    ComPtr<ID3D11DeviceContext> m_context{};
    ComPtr<IDXGISwapChain> m_swap{};
    ComPtr<ID3D11RenderTargetView> m_target{};
    ComPtr<ID3D11DepthStencilView> m_depthStencilView{};

    ComPtr<ID3D11Buffer> m_constantBuffer{};
    ComPtr<ID3D11Buffer> m_colorBuffer{};
    ComPtr<ID3D11Buffer> m_lightingBuffer{};
    ComPtr<ID3D11SamplerState> m_sampler{};

    ComPtr<ID3D11VertexShader> m_VS{};
    ComPtr<ID3D11PixelShader> m_PS{};
    ComPtr<ID3D11InputLayout> m_layout{};

    ID3D11Buffer* m_vertexBuffer = nullptr;
    ID3D11Buffer* m_indexBuffer = nullptr;
    ID3D11PixelShader* m_guiPS = nullptr;
    ID3D11Buffer* m_meshVertexBuffer = nullptr;
    ID3D11Buffer* m_meshIndexBuffer = nullptr;
    UINT m_meshIndexCount{};

    //Viewport
    ComPtr<ID3D11Texture2D> m_sceneTexture{};
    ComPtr<ID3D11ShaderResourceView> m_sceneSRV{};
    ComPtr<ID3D11RenderTargetView> m_sceneRTV{};

    ComPtr<ID3D11PixelShader> m_PSTexture{};
    ComPtr<ID3D11PixelShader> m_PSNoTexture{};

    //Shadows
    ComPtr<ID3D11Texture2D> m_shadowMap{};
    ComPtr<ID3D11DepthStencilView> m_shadowDSV{};
    ComPtr<ID3D11ShaderResourceView> m_shadowSRV{};
    ComPtr<ID3D11RasterizerState> m_shadowRasterizer{};
    ComPtr<ID3D11SamplerState> m_shadowSampler{};
    ComPtr<ID3D11Buffer> m_shadowCB{};

    struct ShadowCB {
        XMMATRIX lightViewProj{};
        XMFLOAT3 lightPos{};
        float padding{};
    };

    ComPtr<ID3D11Texture2D> m_sceneDepthStencil{};
    ComPtr<ID3D11DepthStencilView> m_sceneDepthStencilView{};

    //Light Setting
    float m_lightAngle = 0.0f;
    float m_radius = 10.0f;

    XMFLOAT3 m_lightpos = { 5,5,10 };

    std::unique_ptr<Texture> m_viewportTexture{};

    ComPtr<ID3D11RasterizerState> m_defaultRasterizer;
};