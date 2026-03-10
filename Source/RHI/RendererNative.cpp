//***************************************************************************************
// RendererNative.cpp
//***************************************************************************************

#include "RHI/RendererNative.hpp"
#include "RHI/RHIDevice.hpp"

#if defined(PLATFORM_WINDOWS)
#include "RHI/D3D12/D3D12Device.hpp"
#include <d3d12.h>
#include <dxgi1_6.h>
#endif

namespace Framework
{
    //=============================================================================
    // Factory
    //=============================================================================
    UniquePtr<IRendererNative> CreateRendererNative(IRHIDevice* device, RenderTarget* renderTarget)
    {
        if (!device || !renderTarget)
            return nullptr;

        switch (device->GetAPI())
        {
        case RenderAPI::DirectX12:
#if defined(PLATFORM_WINDOWS)
            return MakeUnique<RendererNativeD3D12>(device, renderTarget);
#else
            return nullptr;
#endif

        case RenderAPI::Vulkan:
            return MakeUnique<RendererNativeVulkan>(device, renderTarget);

        default:
            return nullptr;
        }
    }

#if defined(PLATFORM_WINDOWS)

    //=============================================================================
    // RendererNativeD3D12 Implementation
    //=============================================================================
    RendererNativeD3D12::RendererNativeD3D12(IRHIDevice* device, RenderTarget* renderTarget)
        : m_Device(device)
        , m_RenderTarget(renderTarget)
        , m_BackBufferFormat(DXGI_FORMAT_R8G8B8A8_UNORM)
        , m_DepthStencilFormat(DXGI_FORMAT_D24_UNORM_S8_UINT)
    {
        CreateCommandObjects();
        CreateFence();
        QueryMsaaQuality();
    }

    RendererNativeD3D12::~RendererNativeD3D12()
    {
        // Flush any pending commands
        FlushCommandQueue();
        ReleaseCommandObjects();
    }

    void RendererNativeD3D12::CreateCommandObjects()
    {
        auto* d3d12Device = GetDevice();
        if (!d3d12Device)
            return;

        // Create command allocator
        ID3D12CommandAllocator* allocator = nullptr;
        HRESULT hr = d3d12Device->CreateCommandAllocator(
            D3D12_COMMAND_LIST_TYPE_DIRECT,
            IID_PPV_ARGS(&allocator));
        if (SUCCEEDED(hr))
        {
            m_CommandAllocator = allocator;
        }

        // Create command list
        ID3D12GraphicsCommandList* cmdList = nullptr;
        hr = d3d12Device->CreateCommandList(
            0,
            D3D12_COMMAND_LIST_TYPE_DIRECT,
            allocator,
            nullptr,
            IID_PPV_ARGS(&cmdList));
        if (SUCCEEDED(hr))
        {
            cmdList->Close();
            m_CommandList = cmdList;
        }
    }

    void RendererNativeD3D12::CreateFence()
    {
        auto* d3d12Device = GetDevice();
        if (!d3d12Device)
            return;

        ID3D12Fence* fence = nullptr;
        HRESULT hr = d3d12Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
        if (SUCCEEDED(hr))
        {
            m_Fence = fence;
        }
    }

    void RendererNativeD3D12::ReleaseCommandObjects()
    {
        if (m_CommandList)
        {
            static_cast<ID3D12GraphicsCommandList*>(m_CommandList)->Release();
            m_CommandList = nullptr;
        }
        if (m_CommandAllocator)
        {
            static_cast<ID3D12CommandAllocator*>(m_CommandAllocator)->Release();
            m_CommandAllocator = nullptr;
        }
        if (m_Fence)
        {
            static_cast<ID3D12Fence*>(m_Fence)->Release();
            m_Fence = nullptr;
        }
    }

    void RendererNativeD3D12::QueryMsaaQuality()
    {
        auto* d3d12Device = GetDevice();
        if (!d3d12Device)
            return;

        D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS msQualityLevels;
        msQualityLevels.Format = static_cast<DXGI_FORMAT>(m_BackBufferFormat);
        msQualityLevels.SampleCount = 4;
        msQualityLevels.Flags = D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE;
        msQualityLevels.NumQualityLevels = 0;

        HRESULT hr = d3d12Device->CheckFeatureSupport(
            D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS,
            &msQualityLevels,
            sizeof(msQualityLevels));

        if (SUCCEEDED(hr))
        {
            m_4xMsaaQuality = msQualityLevels.NumQualityLevels;
        }
    }

    ID3D12Device* RendererNativeD3D12::GetDevice() const
    {
        if (m_Device && m_Device->GetAPI() == RenderAPI::DirectX12)
        {
            auto* d3d12Device = static_cast<D3D12Device*>(m_Device);
            return d3d12Device->GetNativeDevice();
        }
        return nullptr;
    }

    ID3D12CommandQueue* RendererNativeD3D12::GetCommandQueue() const
    {
        if (m_Device && m_Device->GetAPI() == RenderAPI::DirectX12)
        {
            auto* queue = m_Device->GetGraphicsQueue();
            if (queue)
            {
                auto* d3d12Queue = static_cast<D3D12CommandQueue*>(queue);
                return d3d12Queue->GetNativeQueue();
            }
        }
        return nullptr;
    }

    ID3D12CommandAllocator* RendererNativeD3D12::GetCommandAllocator()
    {
        return static_cast<ID3D12CommandAllocator*>(m_CommandAllocator);
    }

    ID3D12GraphicsCommandList* RendererNativeD3D12::GetCommandList()
    {
        return static_cast<ID3D12GraphicsCommandList*>(m_CommandList);
    }

    ID3D12Fence* RendererNativeD3D12::GetFence()
    {
        return static_cast<ID3D12Fence*>(m_Fence);
    }

    IDXGISwapChain* RendererNativeD3D12::GetSwapChain() const
    {
        if (m_RenderTarget && m_RenderTarget->SwapChain)
        {
            auto* d3d12SwapChain = static_cast<D3D12SwapChain*>(m_RenderTarget->SwapChain.get());
            return d3d12SwapChain->GetNativeSwapChain();
        }
        return nullptr;
    }

    ID3D12Resource* RendererNativeD3D12::GetCurrentBackBuffer() const
    {
        if (m_RenderTarget && m_RenderTarget->SwapChain)
        {
            return static_cast<ID3D12Resource*>(m_RenderTarget->SwapChain->GetCurrentBackBuffer());
        }
        return nullptr;
    }

    ID3D12Resource* RendererNativeD3D12::GetDepthStencilBuffer() const
    {
        if (m_RenderTarget && m_RenderTarget->SwapChain)
        {
            return static_cast<ID3D12Resource*>(m_RenderTarget->SwapChain->GetDepthStencilBuffer());
        }
        return nullptr;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE RendererNativeD3D12::GetCurrentBackBufferView() const
    {
        if (m_RenderTarget && m_RenderTarget->SwapChain)
        {
            void* handle = m_RenderTarget->SwapChain->GetCurrentBackBufferRTV();
            if (handle)
            {
                return *static_cast<D3D12_CPU_DESCRIPTOR_HANDLE*>(handle);
            }
        }
        return D3D12_CPU_DESCRIPTOR_HANDLE{ 0 };
    }

    D3D12_CPU_DESCRIPTOR_HANDLE RendererNativeD3D12::GetDepthStencilView() const
    {
        if (m_RenderTarget && m_RenderTarget->SwapChain)
        {
            void* handle = m_RenderTarget->SwapChain->GetDepthStencilView();
            if (handle)
            {
                return *static_cast<D3D12_CPU_DESCRIPTOR_HANDLE*>(handle);
            }
        }
        return D3D12_CPU_DESCRIPTOR_HANDLE{ 0 };
    }

    D3D12_VIEWPORT RendererNativeD3D12::GetScreenViewport() const
    {
        D3D12_VIEWPORT viewport = {};
        if (m_RenderTarget)
        {
            viewport.TopLeftX = m_RenderTarget->ViewportRect.X;
            viewport.TopLeftY = m_RenderTarget->ViewportRect.Y;
            viewport.Width = m_RenderTarget->ViewportRect.Width;
            viewport.Height = m_RenderTarget->ViewportRect.Height;
            viewport.MinDepth = m_RenderTarget->ViewportRect.MinDepth;
            viewport.MaxDepth = m_RenderTarget->ViewportRect.MaxDepth;
        }
        return viewport;
    }

    D3D12_RECT RendererNativeD3D12::GetScissorRect() const
    {
        D3D12_RECT rect = {};
        if (m_RenderTarget)
        {
            rect.left = m_RenderTarget->Scissor.Left;
            rect.top = m_RenderTarget->Scissor.Top;
            rect.right = m_RenderTarget->Scissor.Right;
            rect.bottom = m_RenderTarget->Scissor.Bottom;
        }
        return rect;
    }

    uint32 RendererNativeD3D12::GetRtvDescriptorSize() const
    {
        if (m_Device)
        {
            return m_Device->GetDescriptorSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        }
        return 0;
    }

    uint32 RendererNativeD3D12::GetDsvDescriptorSize() const
    {
        if (m_Device)
        {
            return m_Device->GetDescriptorSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
        }
        return 0;
    }

    uint32 RendererNativeD3D12::GetCbvSrvUavDescriptorSize() const
    {
        if (m_Device)
        {
            return m_Device->GetDescriptorSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        }
        return 0;
    }

    uint32 RendererNativeD3D12::GetBackBufferFormat() const
    {
        return m_BackBufferFormat;
    }

    uint32 RendererNativeD3D12::GetDepthStencilFormat() const
    {
        return m_DepthStencilFormat;
    }

    void RendererNativeD3D12::FlushCommandQueue()
    {
        auto* fence = GetFence();
        auto* cmdQueue = GetCommandQueue();
        if (!fence || !cmdQueue)
            return;

        m_CurrentFence++;

        cmdQueue->Signal(fence, m_CurrentFence);

        if (fence->GetCompletedValue() < m_CurrentFence)
        {
            HANDLE eventHandle = CreateEventEx(nullptr, nullptr, false, EVENT_ALL_ACCESS);
            fence->SetEventOnCompletion(m_CurrentFence, eventHandle);
            WaitForSingleObject(eventHandle, INFINITE);
            CloseHandle(eventHandle);
        }
    }

    void RendererNativeD3D12::Present(bool vsync)
    {
        if (m_RenderTarget && m_RenderTarget->SwapChain)
        {
            m_RenderTarget->SwapChain->Present(vsync);
        }
    }

#endif // PLATFORM_WINDOWS

    //=============================================================================
    // RendererNativeVulkan Implementation (Skeleton)
    //=============================================================================
    RendererNativeVulkan::RendererNativeVulkan(IRHIDevice* device, RenderTarget* renderTarget)
        : m_Device(device)
        , m_RenderTarget(renderTarget)
    {
        // TODO: Initialize Vulkan native objects
    }

} // namespace Framework
