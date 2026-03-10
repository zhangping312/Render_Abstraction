//***************************************************************************************
// VulkanDevice.hpp
// 
// Vulkan implementation of RHI Device.
// This is a skeleton implementation - full implementation requires Vulkan SDK.
//***************************************************************************************

#pragma once

#include "RHI/RHITypes.hpp"
#include "RHI/RHIDevice.hpp"

// Forward declare Vulkan types to avoid requiring Vulkan SDK for compilation
// When implementing, include <vulkan/vulkan.h>
typedef struct VkInstance_T* VkInstance;
typedef struct VkPhysicalDevice_T* VkPhysicalDevice;
typedef struct VkDevice_T* VkDevice;
typedef struct VkQueue_T* VkQueue;
typedef struct VkCommandPool_T* VkCommandPool;
typedef struct VkCommandBuffer_T* VkCommandBuffer;
typedef struct VkSurfaceKHR_T* VkSurfaceKHR;
typedef struct VkSwapchainKHR_T* VkSwapchainKHR;
typedef struct VkFence_T* VkFence;
typedef struct VkSemaphore_T* VkSemaphore;
typedef struct VkImage_T* VkImage;
typedef struct VkImageView_T* VkImageView;
typedef struct VkRenderPass_T* VkRenderPass;
typedef struct VkFramebuffer_T* VkFramebuffer;

namespace Framework
{
    //=============================================================================
    // VulkanCommandQueue
    //=============================================================================
    class VulkanCommandQueue : public IRHICommandQueue
    {
    public:
        VulkanCommandQueue(VkDevice device, uint32 queueFamilyIndex, CommandQueueType type);
        ~VulkanCommandQueue() override;

        CommandQueueType GetType() const override { return m_Type; }

        void ExecuteCommandLists(uint32 count, IRHICommandList* const* commandLists) override;
        void Signal(IRHIFence* fence, uint64 value) override;
        void Wait(IRHIFence* fence, uint64 value) override;

        // Vulkan specific
        VkQueue GetNativeQueue() const { return m_Queue; }
        uint32 GetQueueFamilyIndex() const { return m_QueueFamilyIndex; }

    private:
        VkQueue m_Queue = nullptr;
        uint32 m_QueueFamilyIndex = 0;
        CommandQueueType m_Type;
    };

    //=============================================================================
    // VulkanCommandList
    //=============================================================================
    class VulkanCommandList : public IRHICommandList
    {
    public:
        VulkanCommandList(VkDevice device, VkCommandPool pool, CommandQueueType type);
        ~VulkanCommandList() override;

        CommandQueueType GetType() const override { return m_Type; }

        void Reset() override;
        void Close() override;

        void SetViewport(const Viewport& viewport) override;
        void SetScissorRect(const ScissorRect& rect) override;

        void ClearRenderTarget(void* rtvHandle, const ClearColor& color) override;
        void ClearDepthStencilView(void* dsvHandle, const DepthStencilClearValue& value,
            bool clearDepth, bool clearStencil) override;

        void ResourceBarrier(void* resource, uint32 stateBefore, uint32 stateAfter) override;

        void* GetNativeHandle() const override { return m_CommandBuffer; }

        // Vulkan specific
        VkCommandBuffer GetNativeCommandBuffer() const { return m_CommandBuffer; }

    private:
        VkDevice m_Device = nullptr;
        VkCommandPool m_Pool = nullptr;
        VkCommandBuffer m_CommandBuffer = nullptr;
        CommandQueueType m_Type;
        bool m_IsRecording = false;
    };

    //=============================================================================
    // VulkanFence
    //=============================================================================
    class VulkanFence : public IRHIFence
    {
    public:
        VulkanFence(VkDevice device, uint64 initialValue);
        ~VulkanFence() override;

        uint64 GetCompletedValue() const override;
        void SetEventOnCompletion(uint64 value, void* event) override;
        void Wait(uint64 value) override;

        // Vulkan specific
        VkFence GetNativeFence() const { return m_Fence; }

    private:
        VkDevice m_Device = nullptr;
        VkFence m_Fence = nullptr;
        uint64 m_Value = 0;
    };

    //=============================================================================
    // VulkanSwapChain
    //=============================================================================
    class VulkanSwapChain : public IRHISwapChain
    {
    public:
        VulkanSwapChain(
            VkDevice device,
            VkPhysicalDevice physicalDevice,
            VkSurfaceKHR surface,
            const SurfaceConfig& config);
        ~VulkanSwapChain() override;

        uint32 GetWidth() const override { return m_Width; }
        uint32 GetHeight() const override { return m_Height; }
        uint32 GetBufferCount() const override { return m_BufferCount; }
        uint32 GetCurrentBackBufferIndex() const override { return m_CurrentImageIndex; }

        void Resize(uint32 width, uint32 height) override;
        void Present(bool vsync) override;

        void* GetCurrentBackBuffer() const override;
        void* GetBackBuffer(uint32 index) const override;
        void* GetCurrentBackBufferRTV() const override;
        void* GetDepthStencilView() const override;
        void* GetDepthStencilBuffer() const override;

        // Vulkan specific
        VkSwapchainKHR GetNativeSwapChain() const { return m_SwapChain; }
        bool AcquireNextImage();

    private:
        void CreateSwapChain();
        void CreateImageViews();
        void CreateDepthResources();
        void Cleanup();

    private:
        VkDevice m_Device = nullptr;
        VkPhysicalDevice m_PhysicalDevice = nullptr;
        VkSurfaceKHR m_Surface = nullptr;
        VkSwapchainKHR m_SwapChain = nullptr;

        std::vector<VkImage> m_Images;
        std::vector<VkImageView> m_ImageViews;
        
        VkImage m_DepthImage = nullptr;
        VkImageView m_DepthImageView = nullptr;
        // VkDeviceMemory m_DepthImageMemory = nullptr;

        uint32 m_Width = 0;
        uint32 m_Height = 0;
        uint32 m_BufferCount = 0;
        uint32 m_CurrentImageIndex = 0;

        SurfaceConfig m_Config;
    };

    //=============================================================================
    // VulkanDevice
    //=============================================================================
    class VulkanDevice : public IRHIDevice
    {
    public:
        VulkanDevice();
        ~VulkanDevice() override;

        bool Initialize(const RenderDeviceConfig& config);

        //-------------------------------------------------------------------------
        // IRHIDevice Implementation
        //-------------------------------------------------------------------------
        RenderAPI GetAPI() const override { return RenderAPI::Vulkan; }
        const GPUInfo& GetGPUInfo() const override { return m_GPUInfo; }
        bool IsValid() const override { return m_Device != nullptr; }

        IRHICommandQueue* GetGraphicsQueue() override { return m_GraphicsQueue.get(); }
        IRHICommandQueue* GetComputeQueue() override { return m_ComputeQueue.get(); }
        IRHICommandQueue* GetCopyQueue() override { return m_TransferQueue.get(); }

        UniquePtr<IRHISwapChain> CreateSwapChain(
            const NativeWindowHandle& window,
            const SurfaceConfig& config) override;

        UniquePtr<IRHICommandList> CreateCommandList(CommandQueueType type) override;
        UniquePtr<IRHIFence> CreateFence(uint64 initialValue) override;

        void WaitIdle() override;

        uint32 GetDescriptorSize(uint32 type) const override;

        //-------------------------------------------------------------------------
        // Vulkan Specific Access
        //-------------------------------------------------------------------------
        VkInstance GetInstance() const { return m_Instance; }
        VkPhysicalDevice GetPhysicalDevice() const { return m_PhysicalDevice; }
        VkDevice GetNativeDevice() const { return m_Device; }

    private:
        bool CreateInstance(const RenderDeviceConfig& config);
        bool SelectPhysicalDevice(const RenderDeviceConfig& config);
        bool CreateLogicalDevice(const RenderDeviceConfig& config);
        void FindQueueFamilies();
        VkSurfaceKHR CreateSurface(const NativeWindowHandle& window);

    private:
        VkInstance m_Instance = nullptr;
        VkPhysicalDevice m_PhysicalDevice = nullptr;
        VkDevice m_Device = nullptr;

        GPUInfo m_GPUInfo;

        // Queue family indices
        uint32 m_GraphicsQueueFamily = UINT32_MAX;
        uint32 m_ComputeQueueFamily = UINT32_MAX;
        uint32 m_TransferQueueFamily = UINT32_MAX;

        // Command pools
        VkCommandPool m_GraphicsCommandPool = nullptr;
        VkCommandPool m_ComputeCommandPool = nullptr;
        VkCommandPool m_TransferCommandPool = nullptr;

        // Command queues
        UniquePtr<VulkanCommandQueue> m_GraphicsQueue;
        UniquePtr<VulkanCommandQueue> m_ComputeQueue;
        UniquePtr<VulkanCommandQueue> m_TransferQueue;

        // Configuration
        RenderDeviceConfig m_Config;

        // Validation layers
        bool m_ValidationEnabled = false;
    };

    //=============================================================================
    // Vulkan GPU Enumeration
    //=============================================================================
    std::vector<GPUInfo> EnumerateVulkanGPUs();

    //=============================================================================
    // Vulkan Availability Check
    //=============================================================================
    bool IsVulkanAvailable();

} // namespace Framework
