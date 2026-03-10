//***************************************************************************************
// RHIDevice.hpp
// 
// Render Hardware Interface - Device abstraction.
// Represents a GPU device and provides resource creation.
//***************************************************************************************

#pragma once

#include "RHITypes.hpp"
#include "Platform/PlatformTypes.hpp"

namespace Framework
{
    //=============================================================================
    // IRHIDevice - Abstract GPU Device Interface
    //=============================================================================
    class IRHIDevice
    {
    public:
        virtual ~IRHIDevice() = default;

        //-------------------------------------------------------------------------
        // Device Information
        //-------------------------------------------------------------------------
        virtual RenderAPI GetAPI() const = 0;
        virtual const GPUInfo& GetGPUInfo() const = 0;
        virtual bool IsValid() const = 0;

        //-------------------------------------------------------------------------
        // Command Queue Access
        //-------------------------------------------------------------------------
        virtual IRHICommandQueue* GetGraphicsQueue() = 0;
        virtual IRHICommandQueue* GetComputeQueue() = 0;
        virtual IRHICommandQueue* GetCopyQueue() = 0;

        //-------------------------------------------------------------------------
        // Resource Creation
        //-------------------------------------------------------------------------
        virtual UniquePtr<IRHISwapChain> CreateSwapChain(
            const NativeWindowHandle& window,
            const SurfaceConfig& config) = 0;

        virtual UniquePtr<IRHICommandList> CreateCommandList(
            CommandQueueType type = CommandQueueType::Graphics) = 0;

        virtual UniquePtr<IRHIFence> CreateFence(uint64 initialValue = 0) = 0;

        // TODO: Add more resource creation methods
        // virtual UniquePtr<IRHIBuffer> CreateBuffer(const BufferDesc& desc) = 0;
        // virtual UniquePtr<IRHITexture> CreateTexture(const TextureDesc& desc) = 0;
        // virtual UniquePtr<IRHIPipelineState> CreatePipelineState(const PipelineStateDesc& desc) = 0;

        //-------------------------------------------------------------------------
        // Synchronization
        //-------------------------------------------------------------------------
        virtual void WaitIdle() = 0;

        //-------------------------------------------------------------------------
        // Descriptor Sizes (for D3D12 compatibility)
        //-------------------------------------------------------------------------
        virtual uint32 GetDescriptorSize(uint32 type) const = 0;
    };

    //=============================================================================
    // IRHICommandQueue - Command Queue Interface
    //=============================================================================
    class IRHICommandQueue
    {
    public:
        virtual ~IRHICommandQueue() = default;

        virtual CommandQueueType GetType() const = 0;
        
        virtual void ExecuteCommandLists(
            uint32 count,
            IRHICommandList* const* commandLists) = 0;

        virtual void Signal(IRHIFence* fence, uint64 value) = 0;
        virtual void Wait(IRHIFence* fence, uint64 value) = 0;
    };

    //=============================================================================
    // IRHICommandList - Command List Interface
    //=============================================================================
    class IRHICommandList
    {
    public:
        virtual ~IRHICommandList() = default;

        virtual CommandQueueType GetType() const = 0;
        
        //-------------------------------------------------------------------------
        // Command List State
        //-------------------------------------------------------------------------
        virtual void Reset() = 0;
        virtual void Close() = 0;

        //-------------------------------------------------------------------------
        // Render Target Operations
        //-------------------------------------------------------------------------
        virtual void SetViewport(const Viewport& viewport) = 0;
        virtual void SetScissorRect(const ScissorRect& rect) = 0;
        
        virtual void ClearRenderTarget(
            void* rtvHandle,  // API-specific handle
            const ClearColor& color) = 0;

        virtual void ClearDepthStencilView(
            void* dsvHandle,  // API-specific handle
            const DepthStencilClearValue& value,
            bool clearDepth = true,
            bool clearStencil = true) = 0;

        //-------------------------------------------------------------------------
        // Resource Barriers
        //-------------------------------------------------------------------------
        virtual void ResourceBarrier(
            void* resource,   // API-specific resource
            uint32 stateBefore,
            uint32 stateAfter) = 0;

        //-------------------------------------------------------------------------
        // Native Handle Access (for legacy code compatibility)
        //-------------------------------------------------------------------------
        virtual void* GetNativeHandle() const = 0;
    };

    //=============================================================================
    // IRHISwapChain - Swap Chain Interface
    //=============================================================================
    class IRHISwapChain
    {
    public:
        virtual ~IRHISwapChain() = default;

        virtual uint32 GetWidth() const = 0;
        virtual uint32 GetHeight() const = 0;
        virtual uint32 GetBufferCount() const = 0;
        virtual uint32 GetCurrentBackBufferIndex() const = 0;

        virtual void Resize(uint32 width, uint32 height) = 0;
        virtual void Present(bool vsync = true) = 0;

        //-------------------------------------------------------------------------
        // Back Buffer Access
        //-------------------------------------------------------------------------
        virtual void* GetCurrentBackBuffer() const = 0;  // API-specific resource
        virtual void* GetBackBuffer(uint32 index) const = 0;
        virtual void* GetCurrentBackBufferRTV() const = 0;  // API-specific RTV handle
        virtual void* GetDepthStencilView() const = 0;      // API-specific DSV handle
        virtual void* GetDepthStencilBuffer() const = 0;    // API-specific resource
    };

    //=============================================================================
    // IRHIFence - GPU Synchronization Fence
    //=============================================================================
    class IRHIFence
    {
    public:
        virtual ~IRHIFence() = default;

        virtual uint64 GetCompletedValue() const = 0;
        virtual void SetEventOnCompletion(uint64 value, void* event) = 0;
        virtual void Wait(uint64 value) = 0;
    };

    //=============================================================================
    // Device Factory
    //=============================================================================
    UniquePtr<IRHIDevice> CreateRHIDevice(const RenderDeviceConfig& config);

    // Enumerate available GPUs for a specific API
    std::vector<GPUInfo> EnumerateGPUs(RenderAPI api);

} // namespace Framework
