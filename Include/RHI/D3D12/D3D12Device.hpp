//***************************************************************************************
// D3D12Device.hpp
// 
// DirectX 12 implementation of RHI Device.
//***************************************************************************************

#pragma once

// Include d3dx12.h first to get D3D12 types
#include "Graphics/d3dx12.h"

// Then include RHI headers
#include "RHI/RHITypes.hpp"
#include "RHI/RHIDevice.hpp"

namespace Framework
{
    //=============================================================================
    // D3D12CommandQueue
    //=============================================================================
    class D3D12CommandQueue : public IRHICommandQueue
    {
    public:
        D3D12CommandQueue(ID3D12Device* device, CommandQueueType type);
        ~D3D12CommandQueue() override;

        CommandQueueType GetType() const override { return m_Type; }

        void ExecuteCommandLists(uint32 count, IRHICommandList* const* commandLists) override;
        void Signal(IRHIFence* fence, uint64 value) override;
        void Wait(IRHIFence* fence, uint64 value) override;

        // D3D12 specific
        ID3D12CommandQueue* GetNativeQueue() const { return m_Queue.Get(); }

    private:
        ComPtr<ID3D12CommandQueue> m_Queue;
        CommandQueueType m_Type;
    };

    //=============================================================================
    // D3D12CommandList
    //=============================================================================
    class D3D12CommandList : public IRHICommandList
    {
    public:
        D3D12CommandList(ID3D12Device* device, CommandQueueType type);
        ~D3D12CommandList() override;

        CommandQueueType GetType() const override { return m_Type; }

        void Reset() override;
        void Close() override;

        void SetViewport(const Viewport& viewport) override;
        void SetScissorRect(const ScissorRect& rect) override;

        void ClearRenderTarget(void* rtvHandle, const ClearColor& color) override;
        void ClearDepthStencilView(void* dsvHandle, const DepthStencilClearValue& value,
            bool clearDepth, bool clearStencil) override;

        void ResourceBarrier(void* resource, uint32 stateBefore, uint32 stateAfter) override;

        void* GetNativeHandle() const override { return m_CommandList.Get(); }

        // D3D12 specific
        ID3D12GraphicsCommandList* GetNativeCommandList() const { return m_CommandList.Get(); }
        ID3D12CommandAllocator* GetAllocator() const { return m_Allocator.Get(); }

    private:
        ComPtr<ID3D12GraphicsCommandList> m_CommandList;
        ComPtr<ID3D12CommandAllocator> m_Allocator;
        CommandQueueType m_Type;
        bool m_IsOpen = false;
    };

    //=============================================================================
    // D3D12Fence
    //=============================================================================
    class D3D12Fence : public IRHIFence
    {
    public:
        D3D12Fence(ID3D12Device* device, uint64 initialValue);
        ~D3D12Fence() override;

        uint64 GetCompletedValue() const override;
        void SetEventOnCompletion(uint64 value, void* event) override;
        void Wait(uint64 value) override;

        // D3D12 specific
        ID3D12Fence* GetNativeFence() const { return m_Fence.Get(); }

    private:
        ComPtr<ID3D12Fence> m_Fence;
        HANDLE m_Event = nullptr;
    };

    //=============================================================================
    // D3D12SwapChain
    //=============================================================================
    class D3D12SwapChain : public IRHISwapChain
    {
    public:
        D3D12SwapChain(
            ID3D12Device* device,
            IDXGIFactory4* factory,
            ID3D12CommandQueue* queue,
            const NativeWindowHandle& window,
            const SurfaceConfig& config);
        ~D3D12SwapChain() override;

        uint32 GetWidth() const override { return m_Width; }
        uint32 GetHeight() const override { return m_Height; }
        uint32 GetBufferCount() const override { return m_BufferCount; }
        uint32 GetCurrentBackBufferIndex() const override;

        void Resize(uint32 width, uint32 height) override;
        void Present(bool vsync) override;

        void* GetCurrentBackBuffer() const override;
        void* GetBackBuffer(uint32 index) const override;
        void* GetCurrentBackBufferRTV() const override;
        void* GetDepthStencilView() const override;
        void* GetDepthStencilBuffer() const override;

        // D3D12 specific
        IDXGISwapChain3* GetNativeSwapChain() const { return m_SwapChain.Get(); }
        DXGI_FORMAT GetBackBufferFormat() const { return m_BackBufferFormat; }
        DXGI_FORMAT GetDepthStencilFormat() const { return m_DepthStencilFormat; }

    private:
        void CreateRenderTargetViews();
        void CreateDepthStencilBuffer();

    private:
        ID3D12Device* m_Device = nullptr;
        ComPtr<IDXGISwapChain3> m_SwapChain;
        
        uint32 m_Width = 0;
        uint32 m_Height = 0;
        uint32 m_BufferCount = 2;
        
        DXGI_FORMAT m_BackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
        DXGI_FORMAT m_DepthStencilFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

        // Back buffers
        std::vector<ComPtr<ID3D12Resource>> m_BackBuffers;
        ComPtr<ID3D12Resource> m_DepthStencilBuffer;

        // Descriptor heaps
        ComPtr<ID3D12DescriptorHeap> m_RtvHeap;
        ComPtr<ID3D12DescriptorHeap> m_DsvHeap;
        uint32 m_RtvDescriptorSize = 0;
    };

    //=============================================================================
    // D3D12Device
    //=============================================================================
    class D3D12Device : public IRHIDevice
    {
    public:
        D3D12Device();
        ~D3D12Device() override;

        bool Initialize(const RenderDeviceConfig& config);

        //-------------------------------------------------------------------------
        // IRHIDevice Implementation
        //-------------------------------------------------------------------------
        RenderAPI GetAPI() const override { return RenderAPI::DirectX12; }
        const GPUInfo& GetGPUInfo() const override { return m_GPUInfo; }
        bool IsValid() const override { return m_Device != nullptr; }

        IRHICommandQueue* GetGraphicsQueue() override { return m_GraphicsQueue.get(); }
        IRHICommandQueue* GetComputeQueue() override { return m_ComputeQueue.get(); }
        IRHICommandQueue* GetCopyQueue() override { return m_CopyQueue.get(); }

        UniquePtr<IRHISwapChain> CreateSwapChain(
            const NativeWindowHandle& window,
            const SurfaceConfig& config) override;

        UniquePtr<IRHICommandList> CreateCommandList(CommandQueueType type) override;
        UniquePtr<IRHIFence> CreateFence(uint64 initialValue) override;

        void WaitIdle() override;

        uint32 GetDescriptorSize(uint32 type) const override;

        //-------------------------------------------------------------------------
        // D3D12 Specific Access
        //-------------------------------------------------------------------------
        ID3D12Device* GetNativeDevice() const { return m_Device.Get(); }
        IDXGIFactory4* GetDXGIFactory() const { return m_DxgiFactory.Get(); }

    private:
        bool CreateDXGIFactory();
        bool SelectAdapter(const RenderDeviceConfig& config);
        bool CreateDevice();
        void CreateCommandQueues();
        void QueryDescriptorSizes();

    private:
        ComPtr<IDXGIFactory4> m_DxgiFactory;
        ComPtr<IDXGIAdapter1> m_Adapter;
        ComPtr<ID3D12Device> m_Device;

        GPUInfo m_GPUInfo;

        // Command queues
        UniquePtr<D3D12CommandQueue> m_GraphicsQueue;
        UniquePtr<D3D12CommandQueue> m_ComputeQueue;
        UniquePtr<D3D12CommandQueue> m_CopyQueue;

        // Descriptor sizes
        uint32 m_RtvDescriptorSize = 0;
        uint32 m_DsvDescriptorSize = 0;
        uint32 m_CbvSrvUavDescriptorSize = 0;
        uint32 m_SamplerDescriptorSize = 0;

        // Configuration
        RenderDeviceConfig m_Config;
    };

    //=============================================================================
    // D3D12 GPU Enumeration
    //=============================================================================
    std::vector<GPUInfo> EnumerateD3D12GPUs();

} // namespace Framework
