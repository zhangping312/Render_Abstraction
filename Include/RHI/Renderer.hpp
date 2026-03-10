//***************************************************************************************
// Renderer.hpp
// 
// High-level Renderer class that manages RHI devices and rendering contexts.
// Supports multiple APIs, multiple GPUs, and multiple windows/viewports.
//***************************************************************************************

#pragma once

#include "RHIDevice.hpp"

namespace Framework
{
    // Forward declarations
    class IWindow;
}

namespace Framework
{
    //=============================================================================
    // Render Target - Represents a renderable surface (window or texture)
    //=============================================================================
    struct RenderTarget
    {
        IWindow*                Window = nullptr;
        UniquePtr<IRHISwapChain> SwapChain;
        IRHIDevice*             Device = nullptr;
        uint32                  ViewportIndex = 0;
        
        // Viewport configuration
        Viewport                ViewportRect;
        ScissorRect             Scissor;
    };

    //=============================================================================
    // Renderer Configuration
    //=============================================================================
    struct RendererConfig
    {
        // Primary device configuration
        RenderDeviceConfig PrimaryDevice;
        
        // Additional devices for multi-API or multi-GPU scenarios
        std::vector<RenderDeviceConfig> AdditionalDevices;
        
        // Default surface configuration
        SurfaceConfig DefaultSurface;
        
        // Enable multi-API mode (e.g., D3D12 + Vulkan side by side)
        bool EnableMultiAPI = false;
    };

    //=============================================================================
    // Renderer - Main rendering system
    //=============================================================================
    class Renderer
    {
    public:
        Renderer() = default;
        ~Renderer();

        FW_NONCOPYABLE(Renderer)

        //-------------------------------------------------------------------------
        // Initialization
        //-------------------------------------------------------------------------
        bool Initialize(const RendererConfig& config);
        void Shutdown();
        bool IsInitialized() const { return m_Initialized; }

        //-------------------------------------------------------------------------
        // Device Access
        //-------------------------------------------------------------------------
        IRHIDevice* GetPrimaryDevice() const { return m_PrimaryDevice.get(); }
        IRHIDevice* GetDevice(uint32 index) const;
        IRHIDevice* GetDeviceByAPI(RenderAPI api) const;
        uint32 GetDeviceCount() const { return static_cast<uint32>(m_Devices.size()); }

        //-------------------------------------------------------------------------
        // Render Target Management
        //-------------------------------------------------------------------------
        
        // Create a render target for a window
        RenderTarget* CreateRenderTarget(
            IWindow* window,
            const SurfaceConfig& config,
            IRHIDevice* device = nullptr);  // nullptr = use primary device

        // Create a render target for a specific viewport within a window
        RenderTarget* CreateViewportRenderTarget(
            IWindow* window,
            const Viewport& viewport,
            const SurfaceConfig& config,
            IRHIDevice* device = nullptr);

        // Destroy a render target
        void DestroyRenderTarget(RenderTarget* target);

        // Get render target for a window
        RenderTarget* GetRenderTarget(IWindow* window) const;

        //-------------------------------------------------------------------------
        // Frame Management
        //-------------------------------------------------------------------------
        void BeginFrame();
        void EndFrame();

        // Present all render targets
        void Present();

        //-------------------------------------------------------------------------
        // Resize Handling
        //-------------------------------------------------------------------------
        void OnWindowResize(IWindow* window, uint32 width, uint32 height);

        //-------------------------------------------------------------------------
        // GPU Information
        //-------------------------------------------------------------------------
        const std::vector<GPUInfo>& GetAvailableGPUs(RenderAPI api);

        //-------------------------------------------------------------------------
        // Configuration
        //-------------------------------------------------------------------------
        const RendererConfig& GetConfig() const { return m_Config; }

    private:
        bool CreateDevice(const RenderDeviceConfig& config, bool isPrimary);

    private:
        RendererConfig m_Config;
        bool m_Initialized = false;

        // Devices
        UniquePtr<IRHIDevice> m_PrimaryDevice;
        std::vector<UniquePtr<IRHIDevice>> m_Devices;

        // Render targets
        std::vector<UniquePtr<RenderTarget>> m_RenderTargets;

        // GPU info cache
        std::unordered_map<RenderAPI, std::vector<GPUInfo>> m_GPUInfoCache;
    };

    //=============================================================================
    // Global Renderer Access
    //=============================================================================
    Renderer& GetRenderer();

} // namespace Framework
