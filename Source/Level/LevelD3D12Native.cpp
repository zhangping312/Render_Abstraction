//***************************************************************************************
// LevelD3D12Native.cpp
//***************************************************************************************

#include "Level/LevelD3D12Native.hpp"
#include "Core/Application.hpp"
#include "RHI/Renderer.hpp"
#include "RHI/RHIDevice.hpp"

namespace Framework
{
    LevelD3D12Native::~LevelD3D12Native()
    {
        m_D3D12NativeOwned.reset();
    }

    void LevelD3D12Native::OnLoad(Application* app)
    {
        Level::OnLoad(app);

        // Create native D3D12 renderer for this level
        if (app)
        {
            auto* device = app->GetPrimaryDevice();
            auto* renderTarget = app->GetMainRenderTarget();
            
            if (device && renderTarget && device->GetAPI() == RenderAPI::DirectX12)
            {
                m_D3D12NativeOwned = MakeUnique<RendererNativeD3D12>(device, renderTarget);
                m_D3D12Native = m_D3D12NativeOwned.get();
            }
            
            FW_ASSERT(m_D3D12Native, "LevelD3D12Native requires D3D12 renderer!");
        }
    }

    void LevelD3D12Native::OnUnload()
    {
        m_D3D12NativeOwned.reset();
        m_D3D12Native = nullptr;
        Level::OnUnload();
    }

    ID3D12Device* LevelD3D12Native::GetDevice() const
    {
        return m_D3D12Native ? m_D3D12Native->GetDevice() : nullptr;
    }

    ID3D12CommandQueue* LevelD3D12Native::GetCommandQueue() const
    {
        return m_D3D12Native ? m_D3D12Native->GetCommandQueue() : nullptr;
    }

    ID3D12CommandAllocator* LevelD3D12Native::GetCommandAllocator() const
    {
        return m_D3D12Native ? m_D3D12Native->GetCommandAllocator() : nullptr;
    }

    ID3D12GraphicsCommandList* LevelD3D12Native::GetCommandList() const
    {
        return m_D3D12Native ? m_D3D12Native->GetCommandList() : nullptr;
    }

    ID3D12Fence* LevelD3D12Native::GetFence() const
    {
        return m_D3D12Native ? m_D3D12Native->GetFence() : nullptr;
    }

    uint64& LevelD3D12Native::GetCurrentFence()
    {
        static uint64 dummy = 0;
        return m_D3D12Native ? m_D3D12Native->GetCurrentFenceValue() : dummy;
    }

    IDXGISwapChain* LevelD3D12Native::GetSwapChain() const
    {
        return m_D3D12Native ? m_D3D12Native->GetSwapChain() : nullptr;
    }

    ID3D12Resource* LevelD3D12Native::CurrentBackBuffer() const
    {
        return m_D3D12Native ? m_D3D12Native->GetCurrentBackBuffer() : nullptr;
    }

    ID3D12Resource* LevelD3D12Native::GetDepthStencilBuffer() const
    {
        return m_D3D12Native ? m_D3D12Native->GetDepthStencilBuffer() : nullptr;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE LevelD3D12Native::CurrentBackBufferView() const
    {
        if (m_D3D12Native)
            return m_D3D12Native->GetCurrentBackBufferView();
        return {};
    }

    D3D12_CPU_DESCRIPTOR_HANDLE LevelD3D12Native::DepthStencilView() const
    {
        if (m_D3D12Native)
            return m_D3D12Native->GetDepthStencilView();
        return {};
    }

    D3D12_VIEWPORT LevelD3D12Native::GetScreenViewport() const
    {
        if (m_D3D12Native)
            return m_D3D12Native->GetScreenViewport();
        return {};
    }

    D3D12_RECT LevelD3D12Native::GetScissorRect() const
    {
        if (m_D3D12Native)
            return m_D3D12Native->GetScissorRect();
        return {};
    }

    uint32 LevelD3D12Native::GetRtvDescriptorSize() const
    {
        return m_D3D12Native ? m_D3D12Native->GetRtvDescriptorSize() : 0;
    }

    uint32 LevelD3D12Native::GetDsvDescriptorSize() const
    {
        return m_D3D12Native ? m_D3D12Native->GetDsvDescriptorSize() : 0;
    }

    uint32 LevelD3D12Native::GetCbvSrvUavDescriptorSize() const
    {
        return m_D3D12Native ? m_D3D12Native->GetCbvSrvUavDescriptorSize() : 0;
    }

    DXGI_FORMAT LevelD3D12Native::GetBackBufferFormat() const
    {
        return m_D3D12Native ? static_cast<DXGI_FORMAT>(m_D3D12Native->GetBackBufferFormat()) : DXGI_FORMAT_R8G8B8A8_UNORM;
    }

    DXGI_FORMAT LevelD3D12Native::GetDepthStencilFormat() const
    {
        return m_D3D12Native ? static_cast<DXGI_FORMAT>(m_D3D12Native->GetDepthStencilFormat()) : DXGI_FORMAT_D24_UNORM_S8_UINT;
    }

    bool LevelD3D12Native::Get4xMsaaState() const
    {
        return m_D3D12Native ? m_D3D12Native->Get4xMsaaState() : false;
    }

    uint32 LevelD3D12Native::Get4xMsaaQuality() const
    {
        return m_D3D12Native ? m_D3D12Native->Get4xMsaaQuality() : 0;
    }

    void LevelD3D12Native::FlushCommandQueue()
    {
        if (m_D3D12Native)
            m_D3D12Native->FlushCommandQueue();
    }

    void LevelD3D12Native::Present(bool vsync)
    {
        if (m_D3D12Native)
            m_D3D12Native->Present(vsync);
    }

} // namespace Framework
