//***************************************************************************************
// RHITypes.hpp
// 
// Render Hardware Interface - Common types and enumerations.
// This provides a platform-agnostic abstraction over graphics APIs.
//***************************************************************************************

#pragma once

#include "Core/Prerequisites.hpp"

namespace Framework
{
    // Forward declare NativeWindowHandle (defined in PlatformTypes.hpp)
    struct NativeWindowHandle;
}

namespace Framework
{
    //=============================================================================
    // Render API Types
    //=============================================================================
    enum class RenderAPI
    {
        None = 0,
        DirectX12,
        Vulkan,
        DirectX11,    // Legacy support
        OpenGL,       // Legacy support
        Metal,        // macOS/iOS
        Count
    };

    inline const char* RenderAPIToString(RenderAPI api)
    {
        switch (api)
        {
            case RenderAPI::DirectX12: return "DirectX 12";
            case RenderAPI::Vulkan:    return "Vulkan";
            case RenderAPI::DirectX11: return "DirectX 11";
            case RenderAPI::OpenGL:    return "OpenGL";
            case RenderAPI::Metal:     return "Metal";
            default:                   return "Unknown";
        }
    }

    //=============================================================================
    // GPU/Adapter Selection
    //=============================================================================
    enum class GPUPreference
    {
        HighPerformance,    // Prefer discrete GPU
        LowPower,           // Prefer integrated GPU
        Specific,           // Use specific adapter by index
        Software            // Use software rasterizer (WARP/SwiftShader)
    };

    struct GPUInfo
    {
        std::wstring Name;
        uint64       DedicatedVideoMemory = 0;
        uint64       DedicatedSystemMemory = 0;
        uint64       SharedSystemMemory = 0;
        uint32       VendorId = 0;
        uint32       DeviceId = 0;
        uint32       AdapterIndex = 0;
        bool         IsDiscrete = false;
        bool         SupportsRayTracing = false;
        bool         SupportsMeshShaders = false;
    };

    //=============================================================================
    // Multi-GPU Configuration
    //=============================================================================
    enum class MultiGPUMode
    {
        Single,             // Use single GPU
        LinkedMultiGPU,     // SLI/CrossFire style linked GPUs
        UnlinkedMultiGPU,   // Independent GPUs for different tasks
        Explicit            // Explicit multi-adapter (D3D12/Vulkan)
    };

    struct GPUAssignment
    {
        uint32 AdapterIndex = 0;
        enum class Role
        {
            Primary,        // Main rendering
            Secondary,      // Secondary rendering
            Compute,        // Compute-only tasks
            PostProcess,    // Post-processing
            Transfer        // Data transfer
        } AssignedRole = Role::Primary;
    };

    //=============================================================================
    // Threading Configuration
    //=============================================================================
    enum class ThreadingMode
    {
        SingleThreaded,     // All rendering on main thread
        MultiThreaded,      // Command list recording on multiple threads
        Async               // Async compute and transfer queues
    };

    struct ThreadingConfig
    {
        ThreadingMode Mode = ThreadingMode::SingleThreaded;
        uint32 NumRenderThreads = 0;    // 0 = auto-detect
        bool   UseAsyncCompute = false;
        bool   UseAsyncTransfer = false;
    };

    //=============================================================================
    // Render Device Configuration
    //=============================================================================
    struct RenderDeviceConfig
    {
        // API Selection
        RenderAPI API = RenderAPI::DirectX12;
        
        // GPU Selection
        GPUPreference GPUPref = GPUPreference::HighPerformance;
        uint32 PreferredAdapterIndex = 0;  // Used when GPUPref is Specific
        
        // Multi-GPU
        MultiGPUMode MultiGPU = MultiGPUMode::Single;
        std::vector<GPUAssignment> GPUAssignments;
        
        // Threading
        ThreadingConfig Threading;
        
        // Debug/Validation
        bool EnableDebugLayer = false;
        bool EnableGPUValidation = false;
        bool EnablePIX = false;
        
        // Features
        bool EnableRayTracing = false;
        bool EnableMeshShaders = false;
        bool EnableVariableRateShading = false;
        
        // Swap Chain
        uint32 SwapChainBufferCount = 2;
        bool   EnableVSync = true;
        bool   AllowTearing = false;
    };

    //=============================================================================
    // Surface/Swap Chain Configuration
    //=============================================================================
    enum class SurfaceFormat
    {
        RGBA8_UNORM,
        RGBA8_SRGB,
        BGRA8_UNORM,
        BGRA8_SRGB,
        RGB10A2_UNORM,
        RGBA16_FLOAT,
        Default
    };

    enum class DepthFormat
    {
        D24_UNORM_S8_UINT,
        D32_FLOAT,
        D32_FLOAT_S8_UINT,
        None
    };

    enum class PresentMode
    {
        Immediate,      // No VSync, may tear
        VSync,          // VSync, no tearing
        Mailbox,        // Triple buffering
        FIFO            // VSync with queue
    };

    struct SurfaceConfig
    {
        uint32        Width = 1280;
        uint32        Height = 720;
        SurfaceFormat Format = SurfaceFormat::Default;
        DepthFormat   DepthStencilFormat = DepthFormat::D24_UNORM_S8_UINT;
        PresentMode   Present = PresentMode::VSync;
        uint32        SampleCount = 1;      // MSAA sample count
        uint32        BufferCount = 2;
        bool          AllowTearing = false;
    };

    //=============================================================================
    // Command Queue Types
    //=============================================================================
    enum class CommandQueueType
    {
        Graphics,       // Graphics + Compute + Copy
        Compute,        // Compute + Copy
        Copy,           // Copy only
        Count
    };

    //=============================================================================
    // Resource Types (Forward declarations for RHI resources)
    //=============================================================================
    class IRHIDevice;
    class IRHICommandQueue;
    class IRHICommandList;
    class IRHISwapChain;
    class IRHIBuffer;
    class IRHITexture;
    class IRHIPipelineState;
    class IRHIRootSignature;
    class IRHIDescriptorHeap;
    class IRHIFence;

    //=============================================================================
    // Viewport and Scissor
    //=============================================================================
    struct Viewport
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Width = 0.0f;
        float Height = 0.0f;
        float MinDepth = 0.0f;
        float MaxDepth = 1.0f;
    };

    struct ScissorRect
    {
        int32 Left = 0;
        int32 Top = 0;
        int32 Right = 0;
        int32 Bottom = 0;
    };

    //=============================================================================
    // Clear Values
    //=============================================================================
    struct ClearColor
    {
        float R = 0.0f;
        float G = 0.0f;
        float B = 0.0f;
        float A = 1.0f;
    };

    struct DepthStencilClearValue
    {
        float  Depth = 1.0f;
        uint8  Stencil = 0;
    };

} // namespace Framework
