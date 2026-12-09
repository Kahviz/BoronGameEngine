#pragma once

#include "GLOBALS.h"

#if DIRECTX11 == 1
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"d3dcompiler.lib")

#include "IBackend.h"

class BoronGui_implDX11 : public BoronGuiBackends::IBackend {
public:
    void Init() override;
    void Destroy() override;
    void ReSizeViewport(GPUVector2 p_newSize) override;
    void SetBoronGuiNeeds(Borongui::BoronGuiNeeds& p_boronGuiNeeds) override;
    void UpdatePerFrameOBJ(Borongui::PerFrameStuct& p_perFrameStuct) override;
    void UploadBatch(const std::vector<Vertex2d>& p_vertices, const std::vector<uint32_t>& p_indices) override;
    void DrawBatch() override;

    Borongui::BoronGuiNeeds& getBoronGuiNeeds() override;

    void InitGraphics();
    void InitInputLayout();
    void InitShaders();

    void CreateViewportConstantBuffer();
    void UpdateViewportConstantBuffer(GPUVector2 p_size);
    void CreateSamplerState();

    void SetScissorRect(const BML::Vec2& p_pos, const BML::Vec2& p_size);

    void CreateBlendState();
    void CreateRasterizerState();
    void ReSizeViewport(const BML::Vec2& p_newSize);
    void CreateDepthStencilState();
private:
    static  Borongui::BoronGuiNeeds s_boronGuiNeeds;
    static ComPtr<ID3D11Buffer> s_vertexBuffer;
    static ComPtr<ID3D11Buffer> s_indexBuffer;
    static ComPtr<ID3D11InputLayout> s_inputLayout;

    static ComPtr<ID3D11VertexShader> s_vertexShader;
    static ComPtr<ID3D11PixelShader> s_pixelShader;

    static ComPtr<ID3DBlob> s_vertexShaderBlob;
    static ComPtr<ID3DBlob> s_pixelShaderBlob;

    static UINT s_indexCount;

    static ComPtr<ID3D11BlendState> s_blendState;
    static ComPtr<ID3D11RasterizerState> s_rasterizerState;
    static ComPtr<ID3D11Buffer> s_viewportConstantBuffer;

    static GPUVector2 s_viewportSize;

    static std::vector<ID3D11ShaderResourceView*> s_textures;
    static ComPtr<ID3D11SamplerState> s_samplerState;

    static ComPtr<ID3D11DepthStencilState> s_depthStencilState;
};
#endif