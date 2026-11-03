#pragma once

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

#include "Render/D3D/d3dx12.h"
#include "Render/D3D/RaytraceContext.h"

#include "math/math3d.h"

#undef EDITOR

namespace Render
{

using Microsoft::WRL::ComPtr;

class CommandList;

enum TextureFiltering
{
    Trilinear = 0,
    Anisotropic2x = 1,
    Anisotropic4x = 2,
    Anisotropic8x = 3,
    Anisotropic16x = 4,
};

class RenderingPipeline
{
public:
    enum RenderMode
    {
        rm_color = 0,
        rm_color_wire = 1,
        rm_color_point = 2,
        rm_color_line = 3,
        rm_color_range = 4,
        rm_simple = 5,
        rm_simple_decal = 6,
        rm_simple_surface = 7,
        rm_simple_patch = 8,
        rm_sprite_simple = 9,
        rm_sprite = 10,
        rm_sky = 11,
        rm_shadow = 12,
        rm_shadow_cascaded = 13,
        rm_shadow_cube = 14,
        rm_gbuffer = 15,
        rm_gbuffer_overlay = 16,
        rm_gbuffer_instanced = 17,
        rm_gbuffer_surface = 18,
        rm_gbuffer_decal = 19,
        rm_emissive = 20,
        rm_transparent = 21,
        rm_fog = 22,
        rm_tone_mapping = 23,
        rm_count
    };

    enum ComputeMode
    {
        cm_skin = 0,
        cm_denoise_spatial = 1,
        cm_disocclusion_blur = 2,
        cm_lightgrid = 3,
        cm_lighting = 4,
        cm_count
    };

    enum RaytraceMode
    {
        rt_diffuse_gi = 0,
        rt_specular_gi = 1,
        rt_count
    };

    static void Init();

    static void SetFiltering(uint8_t val);
    static void ResizeViewport(int width, int height);

    static void StartRender(CommandList& commandList, RenderingPipeline::RenderMode mode);
    static ID3D12GraphicsCommandList* StartCompute(ComputeMode mode);
    static RaytraceContext StartRaytracing(RaytraceMode mode);

    static void RaytraceStartBuild();
    static void RaytraceBuildAs(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* bottomLevelAsDes);
    static void RaytraceBuildBarrier(ID3D12Resource* resource);
    static void RaytraceFinishBuild();
    static void RaytraceSetGeometryParams(RaytraceMode mode, std::vector<uint32_t> params);

    static constexpr size_t RtxRecordSize = ((D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES + sizeof(uint32_t) - 1) / 32 + 1) * 32;

private:
    static void SetupColorShader();
    static void SetupColorPointShader();
    static void SetupColorLineShader();
    static void SetupColorRangeShader();
    static void SetupSimpleShader();
    static void SetupSimpleSurfaceShader();
    static void SetupSimplePatchShader();
    static void SetupSimpleSpriteShader();
    static void SetupSpriteShader();
    static void SetupSkyShader();
    static void SetupShadowShader();
    static void SetupCascadedShadowShader();
    static void SetupShadowCubeShader();
    static void SetupGBufferShader();
    static void SetupSurfaceShader();
    static void SetupDecalShader();
    static void SetupEmissiveShader();
    static void SetupTransparentShader();
    static void SetupFogShader();
    static void SetupToneMappingShader();

#ifndef EDITOR
    static void SetupSkinShader();
    static void SetupDenoiseShader();
    static void SetupDisocclusionShader();
    static void SetupLightGridShader();
    static void SetupLightingShader();

    static void SetupDiffuseGISignature();
    static void SetupSpecularGISignature();
    static void SetupLocalRtSignature();
    static void SetupRaytracingPipeline(RaytraceMode mode, const uint8_t* code, size_t size, size_t payload);
    static void BuildRaytracingShaderTables(RaytraceMode mode);
#endif

    static void InitResources();

private:
    static uint8_t m_filtering;
    static UINT m_anisotropy[5];

    static CD3DX12_VIEWPORT m_viewport;
    static CD3DX12_RECT m_scissorRect;

    static ComPtr<ID3D12RootSignature> m_rootSignature[rm_count];
    static ComPtr<ID3D12PipelineState> m_pipelineState[rm_count];

    static ComPtr<ID3D12RootSignature> m_computeRootSignature[cm_count];
    static ComPtr<ID3D12PipelineState> m_computePipelineState[cm_count];

    static ComPtr<ID3D12RootSignature> m_dxrGlobalRootSignature[rt_count];
    static ComPtr<ID3D12RootSignature> m_dxrLocalRootSignature;
    static ComPtr<ID3D12StateObject> m_dxrState[rt_count];

    static ComPtr<ID3D12CommandAllocator> m_computeCommandAllocator[cm_count];
    static ComPtr<ID3D12GraphicsCommandList> m_computeCommandList[cm_count];

    static ComPtr<ID3D12CommandAllocator> m_dxrCommandAllocator[rt_count];
    static ComPtr<ID3D12GraphicsCommandList5> m_dxrCommandList[rt_count];

    static ComPtr<ID3D12Resource> m_missShaderTable[rt_count];
    static ComPtr<ID3D12Resource> m_hitGroupShaderTable[rt_count];
    static ComPtr<ID3D12Resource> m_rayGenShaderTable[rt_count];

    static constexpr DXGI_FORMAT DepthFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    static constexpr DXGI_FORMAT EditorDepthFormat = DXGI_FORMAT_D32_FLOAT;

    friend class SceneManager;
    friend class CommandList;
    friend class ComputeContext;
    friend class RaytraceContext;
};

} //namespace Render