//***************************************************************************************
// Renderer.cpp
//***************************************************************************************

#include "RHI/Renderer.hpp"
#include "RHI/D3D12/D3D12Device.hpp"
#include "RHI/Vulkan/VulkanDevice.hpp"
#include "Platform/Window.hpp"

namespace Framework
{
    //=============================================================================
    // Global Renderer Instance
    //=============================================================================
    static UniquePtr<Renderer> s_Renderer;

    Renderer& GetRenderer()
    {
        if (!s_Renderer)
        {
            s_Renderer = MakeUnique<Renderer>();
        }
        return *s_Renderer;
    }

    //=============================================================================
    // RHI Device Factory
    //=============================================================================
    UniquePtr<IRHIDevice> CreateRHIDevice(const RenderDeviceConfig& config)
    {
        switch (config.API)
        {
        case RenderAPI::DirectX12:
        {
            auto device = MakeUnique<D3D12Device>();
            if (device->Initialize(config))
            {
                return device;
            }
            return nullptr;
        }

        case RenderAPI::Vulkan:
        {
            auto device = MakeUnique<VulkanDevice>();
            if (device->Initialize(config))
            {
                return device;
            }
            return nullptr;
        }

        case RenderAPI::DirectX11:
            // TODO: Implement D3D11 backend
            return nullptr;

        case RenderAPI::OpenGL:
            // TODO: Implement OpenGL backend
            return nullptr;

        case RenderAPI::Metal:
            // TODO: Implement Metal backend (macOS only)
            return nullptr;

        default:
            return nullptr;
        }
    }

    std::vector<GPUInfo> EnumerateGPUs(RenderAPI api)
    {
        switch (api)
        {
        case RenderAPI::DirectX12:
            return EnumerateD3D12GPUs();

        case RenderAPI::Vulkan:
            return EnumerateVulkanGPUs();

        default:
            return {};
        }
    }

    //=============================================================================
    // Renderer Implementation
    //=============================================================================
    Renderer::~Renderer()
    {
        Shutdown();
    }

    bool Renderer::Initialize(const RendererConfig& config)
    {
        if (m_Initialized)
            return true;

        m_Config = config;

        // Create primary device
        if (!CreateDevice(config.PrimaryDevice, true))
        {
            return false;
        }

        // Create additional devices for multi-API mode
        if (config.EnableMultiAPI)
        {
            for (const auto& deviceConfig : config.AdditionalDevices)
            {
                CreateDevice(deviceConfig, false);
            }
        }

        m_Initialized = true;
        return true;
    }

    void Renderer::Shutdown()
    {
        if (!m_Initialized)
            return;

        // Wait for all devices to be idle
        for (auto& device : m_Devices)
        {
            if (device)
            {
                device->WaitIdle();
            }
        }

        // Destroy render targets
        m_RenderTargets.clear();

        // Destroy devices
        m_Devices.clear();
        m_PrimaryDevice.reset();

        m_Initialized = false;
    }

    bool Renderer::CreateDevice(const RenderDeviceConfig& config, bool isPrimary)
    {
        auto device = CreateRHIDevice(config);
        if (!device)
        {
            return false;
        }

        if (isPrimary)
        {
            m_PrimaryDevice = std::move(device);
            m_Devices.push_back(UniquePtr<IRHIDevice>()); // Placeholder
        }
        else
        {
            m_Devices.push_back(std::move(device));
        }

        return true;
    }

    IRHIDevice* Renderer::GetDevice(uint32 index) const
    {
        if (index == 0)
            return m_PrimaryDevice.get();

        if (index - 1 < m_Devices.size())
            return m_Devices[index - 1].get();

        return nullptr;
    }

    IRHIDevice* Renderer::GetDeviceByAPI(RenderAPI api) const
    {
        if (m_PrimaryDevice && m_PrimaryDevice->GetAPI() == api)
            return m_PrimaryDevice.get();

        for (const auto& device : m_Devices)
        {
            if (device && device->GetAPI() == api)
                return device.get();
        }

        return nullptr;
    }

    RenderTarget* Renderer::CreateRenderTarget(
        IWindow* window,
        const SurfaceConfig& config,
        IRHIDevice* device)
    {
        if (!window)
            return nullptr;

        if (!device)
            device = m_PrimaryDevice.get();

        if (!device)
            return nullptr;

        auto target = MakeUnique<RenderTarget>();
        target->Window = window;
        target->Device = device;
        target->SwapChain = device->CreateSwapChain(window->GetNativeHandle(), config);

        if (!target->SwapChain)
            return nullptr;

        // Setup viewport
        target->ViewportRect.X = 0;
        target->ViewportRect.Y = 0;
        target->ViewportRect.Width = static_cast<float>(config.Width);
        target->ViewportRect.Height = static_cast<float>(config.Height);
        target->ViewportRect.MinDepth = 0.0f;
        target->ViewportRect.MaxDepth = 1.0f;

        target->Scissor.Left = 0;
        target->Scissor.Top = 0;
        target->Scissor.Right = config.Width;
        target->Scissor.Bottom = config.Height;

        RenderTarget* rawPtr = target.get();
        m_RenderTargets.push_back(std::move(target));

        return rawPtr;
    }

    RenderTarget* Renderer::CreateViewportRenderTarget(
        IWindow* window,
        const Viewport& viewport,
        const SurfaceConfig& config,
        IRHIDevice* device)
    {
        auto target = CreateRenderTarget(window, config, device);
        if (target)
        {
            target->ViewportRect = viewport;
            target->Scissor.Left = static_cast<int32>(viewport.X);
            target->Scissor.Top = static_cast<int32>(viewport.Y);
            target->Scissor.Right = static_cast<int32>(viewport.X + viewport.Width);
            target->Scissor.Bottom = static_cast<int32>(viewport.Y + viewport.Height);
        }
        return target;
    }

    void Renderer::DestroyRenderTarget(RenderTarget* target)
    {
        auto it = std::find_if(m_RenderTargets.begin(), m_RenderTargets.end(),
            [target](const UniquePtr<RenderTarget>& rt) { return rt.get() == target; });

        if (it != m_RenderTargets.end())
        {
            m_RenderTargets.erase(it);
        }
    }

    RenderTarget* Renderer::GetRenderTarget(IWindow* window) const
    {
        for (const auto& target : m_RenderTargets)
        {
            if (target->Window == window)
                return target.get();
        }
        return nullptr;
    }

    void Renderer::BeginFrame()
    {
        // TODO: Implement frame begin logic
        // - Acquire swap chain images
        // - Reset command allocators
    }

    void Renderer::EndFrame()
    {
        // TODO: Implement frame end logic
    }

    void Renderer::Present()
    {
        for (auto& target : m_RenderTargets)
        {
            if (target->SwapChain)
            {
                target->SwapChain->Present(m_Config.DefaultSurface.Present == PresentMode::VSync);
            }
        }
    }

    void Renderer::OnWindowResize(IWindow* window, uint32 width, uint32 height)
    {
        if (width == 0 || height == 0)
            return;

        auto target = GetRenderTarget(window);
        if (target && target->SwapChain)
        {
            // Wait for device to be idle before resizing
            if (target->Device)
            {
                target->Device->WaitIdle();
            }

            target->SwapChain->Resize(width, height);

            // Update viewport
            target->ViewportRect.Width = static_cast<float>(width);
            target->ViewportRect.Height = static_cast<float>(height);
            target->Scissor.Right = width;
            target->Scissor.Bottom = height;
        }
    }

    const std::vector<GPUInfo>& Renderer::GetAvailableGPUs(RenderAPI api)
    {
        auto it = m_GPUInfoCache.find(api);
        if (it == m_GPUInfoCache.end())
        {
            m_GPUInfoCache[api] = EnumerateGPUs(api);
        }
        return m_GPUInfoCache[api];
    }

} // namespace Framework
