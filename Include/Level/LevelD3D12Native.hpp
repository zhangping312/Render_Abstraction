//***************************************************************************************
// LevelD3D12Native.hpp
// 
// Base class for levels that need direct D3D12 API access.
// Use this when you need full control over D3D12 resources and commands.
// 
// This is a business layer decision - if your Level needs native D3D12 access,
// inherit from this class instead of LevelRHI.
//***************************************************************************************

#pragma once

#include "Level.hpp"
#include "RHI/RendererNative.hpp"
#include "Graphics/D3D12Helpers.hpp"
#include "Graphics/d3dx12.h"

namespace Framework
{
    class LevelD3D12Native : public Level
    {
    public:
        LevelD3D12Native() = default;
        virtual ~LevelD3D12Native() override;

        void OnLoad(Application* app) override;
        void OnUnload() override;

    protected:
        //-------------------------------------------------------------------------
        // D3D12 Native Access - convenience methods
        //-------------------------------------------------------------------------
        ID3D12Device* GetDevice() const;
        ID3D12CommandQueue* GetCommandQueue() const;
        ID3D12CommandAllocator* GetCommandAllocator() const;
        ID3D12GraphicsCommandList* GetCommandList() const;
        ID3D12Fence* GetFence() const;
        uint64& GetCurrentFence();

        IDXGISwapChain* GetSwapChain() const;
        ID3D12Resource* CurrentBackBuffer() const;
        ID3D12Resource* GetDepthStencilBuffer() const;

        D3D12_CPU_DESCRIPTOR_HANDLE CurrentBackBufferView() const;
        D3D12_CPU_DESCRIPTOR_HANDLE DepthStencilView() const;

        D3D12_VIEWPORT GetScreenViewport() const;
        D3D12_RECT GetScissorRect() const;

        uint32 GetRtvDescriptorSize() const;
        uint32 GetDsvDescriptorSize() const;
        uint32 GetCbvSrvUavDescriptorSize() const;

        DXGI_FORMAT GetBackBufferFormat() const;
        DXGI_FORMAT GetDepthStencilFormat() const;

        bool Get4xMsaaState() const;
        uint32 Get4xMsaaQuality() const;

        //-------------------------------------------------------------------------
        // Command execution helpers
        //-------------------------------------------------------------------------
        void FlushCommandQueue();
        void Present(bool vsync = true);

        //-------------------------------------------------------------------------
        // Native renderer access
        //-------------------------------------------------------------------------
        RendererNativeD3D12* GetD3D12Native() const { return m_D3D12Native; }

    private:
        UniquePtr<RendererNativeD3D12> m_D3D12NativeOwned;
        RendererNativeD3D12* m_D3D12Native = nullptr;
    };

} // namespace Framework
