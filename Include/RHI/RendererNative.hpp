//***************************************************************************************
// RendererNative.hpp
// 
// Provides access to native/underlying graphics API types.
// Use this when you need direct access to D3D12, Vulkan, etc. types.
// 
// Usage:
//   // In your Level class:
//   if (auto* d3d12 = GetD3D12())
//   {
//       auto* cmdList = d3d12->GetCommandList();
//       auto* device = d3d12->GetDevice();
//       // ... use D3D12 directly
//   }
//***************************************************************************************

#pragma once

#include "RHITypes.hpp"
#include "Renderer.hpp"

// Include D3D12 headers for type definitions
#if defined(PLATFORM_WINDOWS)
#include <d3d12.h>
#include <dxgi1_6.h>
#endif

namespace Framework
{
    // Forward declarations
    class IRHIDevice;
    struct RenderTarget;

    //=============================================================================
    // IRendererNative - Base interface for native API access
    //=============================================================================
    class IRendererNative
    {
    public:
        virtual ~IRendererNative() = default;
        virtual RenderAPI GetAPI() const = 0;
    };

    //=============================================================================
    // RendererNativeD3D12 - DirectX 12 native access
    //=============================================================================
#if defined(PLATFORM_WINDOWS)

    class RendererNativeD3D12 : public IRendererNative
    {
    public:
        RendererNativeD3D12(IRHIDevice* device, RenderTarget* renderTarget);
        ~RendererNativeD3D12() override;

        RenderAPI GetAPI() const override { return RenderAPI::DirectX12; }

        //-------------------------------------------------------------------------
        // Device Access
        //-------------------------------------------------------------------------
        ID3D12Device* GetDevice() const;
        ID3D12CommandQueue* GetCommandQueue() const;

        //-------------------------------------------------------------------------
        // Command List Management
        // Each RendererNative owns its own command allocator and command list
        //-------------------------------------------------------------------------
        ID3D12CommandAllocator* GetCommandAllocator();
        ID3D12GraphicsCommandList* GetCommandList();
        ID3D12Fence* GetFence();
        uint64& GetCurrentFenceValue() { return m_CurrentFence; }

        //-------------------------------------------------------------------------
        // Swap Chain Access
        //-------------------------------------------------------------------------
        IDXGISwapChain* GetSwapChain() const;
        ID3D12Resource* GetCurrentBackBuffer() const;
        ID3D12Resource* GetDepthStencilBuffer() const;

        //-------------------------------------------------------------------------
        // Descriptor Handles
        //-------------------------------------------------------------------------
        D3D12_CPU_DESCRIPTOR_HANDLE GetCurrentBackBufferView() const;
        D3D12_CPU_DESCRIPTOR_HANDLE GetDepthStencilView() const;

        //-------------------------------------------------------------------------
        // Viewport and Scissor
        //-------------------------------------------------------------------------
        D3D12_VIEWPORT GetScreenViewport() const;
        D3D12_RECT GetScissorRect() const;

        //-------------------------------------------------------------------------
        // Descriptor Sizes
        //-------------------------------------------------------------------------
        uint32 GetRtvDescriptorSize() const;
        uint32 GetDsvDescriptorSize() const;
        uint32 GetCbvSrvUavDescriptorSize() const;

        //-------------------------------------------------------------------------
        // Format Settings (returns DXGI_FORMAT values)
        //-------------------------------------------------------------------------
        uint32 GetBackBufferFormat() const;
        uint32 GetDepthStencilFormat() const;

        //-------------------------------------------------------------------------
        // MSAA
        //-------------------------------------------------------------------------
        bool Get4xMsaaState() const { return m_4xMsaaState; }
        uint32 Get4xMsaaQuality() const { return m_4xMsaaQuality; }

        //-------------------------------------------------------------------------
        // Synchronization
        //-------------------------------------------------------------------------
        void FlushCommandQueue();

        //-------------------------------------------------------------------------
        // Present
        //-------------------------------------------------------------------------
        void Present(bool vsync = true);

    private:
        void CreateCommandObjects();
        void CreateFence();
        void QueryMsaaQuality();
        void ReleaseCommandObjects();

    private:
        IRHIDevice* m_Device = nullptr;
        RenderTarget* m_RenderTarget = nullptr;

        // Command objects (owned by this class)
        void* m_CommandAllocator = nullptr;  // ID3D12CommandAllocator*
        void* m_CommandList = nullptr;       // ID3D12GraphicsCommandList*
        void* m_Fence = nullptr;             // ID3D12Fence*
        uint64 m_CurrentFence = 0;

        // MSAA settings
        bool m_4xMsaaState = false;
        uint32 m_4xMsaaQuality = 0;

        // Format settings (DXGI_FORMAT values)
        uint32 m_BackBufferFormat = 0;    // DXGI_FORMAT_R8G8B8A8_UNORM
        uint32 m_DepthStencilFormat = 0;  // DXGI_FORMAT_D24_UNORM_S8_UINT
    };

#endif // PLATFORM_WINDOWS

    //=============================================================================
    // RendererNativeVulkan - Vulkan native access (skeleton)
    //=============================================================================
    class RendererNativeVulkan : public IRendererNative
    {
    public:
        RendererNativeVulkan(IRHIDevice* device, RenderTarget* renderTarget);
        ~RendererNativeVulkan() override = default;

        RenderAPI GetAPI() const override { return RenderAPI::Vulkan; }

        // TODO: Add Vulkan native access methods
        // VkDevice GetDevice() const;
        // VkCommandBuffer GetCommandBuffer() const;
        // etc.

    private:
        IRHIDevice* m_Device = nullptr;
        RenderTarget* m_RenderTarget = nullptr;
    };

    //=============================================================================
    // Factory function to create appropriate native renderer
    //=============================================================================
    UniquePtr<IRendererNative> CreateRendererNative(IRHIDevice* device, RenderTarget* renderTarget);

} // namespace Framework
