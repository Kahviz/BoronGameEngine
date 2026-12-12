#pragma once

#include "GLOBALS.h"

#if DIRECTX11 == 1
#include "IBackend.h"

#include "Structs/BoronGuiNeedsStruct.h"

namespace Borongui {
class BoronGui_implDX11 : public BoronGuiBackends::IBackend {
public:
    void Init() override;
    void Destroy() override;
    void ReSizeViewport(GPUVector2 p_newSize) override;
    void SetBoronGuiNeeds(Borongui::BoronGuiNeedsStruct& p_boronGuiNeeds) override;
    void UpdatePerFrameOBJ(Borongui::PerFrameStruct& p_perFrameStuct) override;
    void UploadBatch(const std::vector<Vertex2d>& p_vertices, const std::vector<uint32_t>& p_indices) override;
    void DrawBatch() override;

    Borongui::BoronGuiNeedsStruct& getBoronGuiNeeds() override;

    void InitGraphics();
    void InitInputLayout();
    void InitShaders();

    void CreateViewportConstantBuffer();
    void UpdateViewportConstantBuffer(GPUVector2 p_size);
    void CreateSamplerState();

    void SetScissorRect(const BML::Vec2& p_pos, const BML::Vec2& p_size);

    void CreateBlendState();
    void CreateRasterizerState();
    void CreateDepthStencilState();
private:
    static Borongui::BoronGuiNeedsStruct s_boronGuiNeeds;

    static Microsoft::WRL::ComPtr<ID3D11Buffer> s_vertexBuffer;
    static Microsoft::WRL::ComPtr<ID3D11Buffer> s_indexBuffer;
    static Microsoft::WRL::ComPtr<ID3D11InputLayout> s_inputLayout;

    static Microsoft::WRL::ComPtr<ID3D11VertexShader> s_vertexShader;
    static Microsoft::WRL::ComPtr<ID3D11PixelShader> s_pixelShader;

    static Microsoft::WRL::ComPtr<ID3DBlob> s_vertexShaderBlob;
    static Microsoft::WRL::ComPtr<ID3DBlob> s_pixelShaderBlob;

    static UINT s_indexCount;

    static Microsoft::WRL::ComPtr<ID3D11BlendState> s_blendState;
    static Microsoft::WRL::ComPtr<ID3D11RasterizerState> s_rasterizerState;
    static Microsoft::WRL::ComPtr<ID3D11Buffer> s_viewportConstantBuffer;

    static GPUVector2 s_viewportSize;

    static std::vector<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> s_textures;
    static Microsoft::WRL::ComPtr<ID3D11SamplerState> s_samplerState;

    static Microsoft::WRL::ComPtr<ID3D11DepthStencilState> s_depthStencilState;
};
};
#endif