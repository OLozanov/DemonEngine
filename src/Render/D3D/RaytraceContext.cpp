#include "RaytraceContext.h"
#include "Render/D3D/RenderingPipeline.h"

namespace Render
{

void RaytraceContext::dispatchRays(UINT width, UINT height)
{
    D3D12_DISPATCH_RAYS_DESC dispatchDesc = {};
    dispatchDesc.HitGroupTable.StartAddress = RenderingPipeline::m_hitGroupShaderTable[m_mode]->GetGPUVirtualAddress();
    dispatchDesc.HitGroupTable.SizeInBytes = RenderingPipeline::m_hitGroupShaderTable[m_mode]->GetDesc().Width;
    dispatchDesc.HitGroupTable.StrideInBytes = RenderingPipeline::RtxRecordSize;
    dispatchDesc.MissShaderTable.StartAddress = RenderingPipeline::m_missShaderTable[m_mode]->GetGPUVirtualAddress();
    dispatchDesc.MissShaderTable.SizeInBytes = RenderingPipeline::m_missShaderTable[m_mode]->GetDesc().Width;
    dispatchDesc.MissShaderTable.StrideInBytes = dispatchDesc.MissShaderTable.SizeInBytes;
    dispatchDesc.RayGenerationShaderRecord.StartAddress = RenderingPipeline::m_rayGenShaderTable[m_mode]->GetGPUVirtualAddress();
    dispatchDesc.RayGenerationShaderRecord.SizeInBytes = RenderingPipeline::m_rayGenShaderTable[m_mode]->GetDesc().Width;
    dispatchDesc.Width = width;
    dispatchDesc.Height = height;
    dispatchDesc.Depth = 1;

    m_commandList->DispatchRays(&dispatchDesc);
}

} //namespace Render