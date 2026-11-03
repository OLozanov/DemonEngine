#pragma once

#include <d3d12.h>
#include <wrl.h>

#include "Render/D3D/D3DInstance.h"
#include "Render/D3D/RaytraceScene.h"
#include "Render/D3D/MemoryBarrier.h"

#include <initializer_list>

namespace Render
{

class RaytraceContext
{
    ID3D12GraphicsCommandList5* m_commandList;
    size_t m_mode;

public:

    //static constexpr size_t RtxRecordSize = ((D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES + sizeof(uint32_t) - 1) / 32 + 1) * 32;

    RaytraceContext(ID3D12GraphicsCommandList5* commandList, size_t mode) 
    : m_commandList(commandList)
    , m_mode(mode)
    {
    }

    operator ID3D12GraphicsCommandList* () { return m_commandList; }

    void finish()
    {
        m_commandList->Close();

        D3DInstance& d3dInstance = D3DInstance::GetInstance();
        d3dInstance.execute(m_commandList);
    }

    template<class T>
    void setConstant(UINT index, const T& constData)
    {
        m_commandList->SetComputeRoot32BitConstants(index, sizeof(T) / 4, &constData, 0);
    }

    void bindConstantBuffer(UINT index, D3D12_GPU_VIRTUAL_ADDRESS buffer)
    {
        m_commandList->SetComputeRootConstantBufferView(index, buffer);
    }

    void bind(UINT index, UINT handle)
    {
        D3DInstance& d3dInstance = D3DInstance::GetInstance();
        m_commandList->SetComputeRootDescriptorTable(index, d3dInstance.GpuDescriptor(handle));
    }

    void bindBuffer(UINT index, D3D12_GPU_VIRTUAL_ADDRESS address)
    {
        m_commandList->SetComputeRootShaderResourceView(index, address);
    }

    void barrier(const std::vector<D3D12_RESOURCE_BARRIER>& barrierList)
    {
        m_commandList->ResourceBarrier(barrierList.size(), barrierList.data());
    }

    void barrier(std::initializer_list<Barrier> barriers)
    {
        m_commandList->ResourceBarrier(barriers.size(), barriers.begin());
    }

    void barrier(const D3D12_RESOURCE_BARRIER& barrier)
    {
        m_commandList->ResourceBarrier(1, &barrier);
    }

    void barrier(BarrierBlock& barrier)
    {
        if (barrier.empty()) return;

        m_commandList->ResourceBarrier(barrier.size(), barrier);

        barrier.clear();
    }

    void dispatchRays(UINT width, UINT height);

    void updateScene(RaytraceScene& raytraceScene) 
    {
        raytraceScene.update(m_commandList);
    }
};

} //namespace Render