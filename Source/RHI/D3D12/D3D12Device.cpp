//***************************************************************************************
// D3D12Device.cpp
//***************************************************************************************

#include "RHI/D3D12/D3D12Device.hpp"
#include "Core/Exception.hpp"

namespace Framework
{
    //=============================================================================
    // D3D12CommandQueue Implementation
    //=============================================================================
    D3D12CommandQueue::D3D12CommandQueue(ID3D12Device* device, CommandQueueType type)
        : m_Type(type)
    {
        D3D12_COMMAND_QUEUE_DESC desc = {};
        
        switch (type)
        {
        case CommandQueueType::Graphics:
            desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
            break;
        case CommandQueueType::Compute:
            desc.Type = D3D12_COMMAND_LIST_TYPE_COMPUTE;
            break;
        case CommandQueueType::Copy:
            desc.Type = D3D12_COMMAND_LIST_TYPE_COPY;
            break;
        default:
            desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
            break;
        }

        desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
        desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
        desc.NodeMask = 0;

        ThrowIfFailed(device->CreateCommandQueue(&desc, IID_PPV_ARGS(&m_Queue)));
    }

    D3D12CommandQueue::~D3D12CommandQueue() = default;

    void D3D12CommandQueue::ExecuteCommandLists(uint32 count, IRHICommandList* const* commandLists)
    {
        std::vector<ID3D12CommandList*> d3dLists(count);
        for (uint32 i = 0; i < count; ++i)
        {
            auto* d3dCmdList = static_cast<D3D12CommandList*>(commandLists[i]);
            d3dLists[i] = d3dCmdList->GetNativeCommandList();
        }
        m_Queue->ExecuteCommandLists(count, d3dLists.data());
    }

    void D3D12CommandQueue::Signal(IRHIFence* fence, uint64 value)
    {
        auto* d3dFence = static_cast<D3D12Fence*>(fence);
        ThrowIfFailed(m_Queue->Signal(d3dFence->GetNativeFence(), value));
    }

    void D3D12CommandQueue::Wait(IRHIFence* fence, uint64 value)
    {
        auto* d3dFence = static_cast<D3D12Fence*>(fence);
        ThrowIfFailed(m_Queue->Wait(d3dFence->GetNativeFence(), value));
    }

    //=============================================================================
    // D3D12CommandList Implementation
    //=============================================================================
    D3D12CommandList::D3D12CommandList(ID3D12Device* device, CommandQueueType type)
        : m_Type(type)
    {
        D3D12_COMMAND_LIST_TYPE d3dType;
        switch (type)
        {
        case CommandQueueType::Graphics:
            d3dType = D3D12_COMMAND_LIST_TYPE_DIRECT;
            break;
        case CommandQueueType::Compute:
            d3dType = D3D12_COMMAND_LIST_TYPE_COMPUTE;
            break;
        case CommandQueueType::Copy:
            d3dType = D3D12_COMMAND_LIST_TYPE_COPY;
            break;
        default:
            d3dType = D3D12_COMMAND_LIST_TYPE_DIRECT;
            break;
        }

        ThrowIfFailed(device->CreateCommandAllocator(d3dType, IID_PPV_ARGS(&m_Allocator)));
        ThrowIfFailed(device->CreateCommandList(0, d3dType, m_Allocator.Get(), nullptr, 
            IID_PPV_ARGS(&m_CommandList)));

        // Start in closed state
        m_CommandList->Close();
        m_IsOpen = false;
    }

    D3D12CommandList::~D3D12CommandList() = default;

    void D3D12CommandList::Reset()
    {
        ThrowIfFailed(m_Allocator->Reset());
        ThrowIfFailed(m_CommandList->Reset(m_Allocator.Get(), nullptr));
        m_IsOpen = true;
    }

    void D3D12CommandList::Close()
    {
        if (m_IsOpen)
        {
            ThrowIfFailed(m_CommandList->Close());
            m_IsOpen = false;
        }
    }

    void D3D12CommandList::SetViewport(const Viewport& viewport)
    {
        D3D12_VIEWPORT d3dViewport;
        d3dViewport.TopLeftX = viewport.X;
        d3dViewport.TopLeftY = viewport.Y;
        d3dViewport.Width = viewport.Width;
        d3dViewport.Height = viewport.Height;
        d3dViewport.MinDepth = viewport.MinDepth;
        d3dViewport.MaxDepth = viewport.MaxDepth;
        m_CommandList->RSSetViewports(1, &d3dViewport);
    }

    void D3D12CommandList::SetScissorRect(const ScissorRect& rect)
    {
        D3D12_RECT d3dRect;
        d3dRect.left = rect.Left;
        d3dRect.top = rect.Top;
        d3dRect.right = rect.Right;
        d3dRect.bottom = rect.Bottom;
        m_CommandList->RSSetScissorRects(1, &d3dRect);
    }

    void D3D12CommandList::ClearRenderTarget(void* rtvHandle, const ClearColor& color)
    {
        float clearColor[4] = { color.R, color.G, color.B, color.A };
        D3D12_CPU_DESCRIPTOR_HANDLE handle = *static_cast<D3D12_CPU_DESCRIPTOR_HANDLE*>(rtvHandle);
        m_CommandList->ClearRenderTargetView(handle, clearColor, 0, nullptr);
    }

    void D3D12CommandList::ClearDepthStencilView(void* dsvHandle, const DepthStencilClearValue& value,
        bool clearDepth, bool clearStencil)
    {
        D3D12_CLEAR_FLAGS flags = static_cast<D3D12_CLEAR_FLAGS>(0);
        if (clearDepth) flags |= D3D12_CLEAR_FLAG_DEPTH;
        if (clearStencil) flags |= D3D12_CLEAR_FLAG_STENCIL;

        D3D12_CPU_DESCRIPTOR_HANDLE handle = *static_cast<D3D12_CPU_DESCRIPTOR_HANDLE*>(dsvHandle);
        m_CommandList->ClearDepthStencilView(handle, flags, value.Depth, value.Stencil, 0, nullptr);
    }

    void D3D12CommandList::ResourceBarrier(void* resource, uint32 stateBefore, uint32 stateAfter)
    {
        auto* d3dResource = static_cast<ID3D12Resource*>(resource);
        auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(
            d3dResource,
            static_cast<D3D12_RESOURCE_STATES>(stateBefore),
            static_cast<D3D12_RESOURCE_STATES>(stateAfter));
        m_CommandList->ResourceBarrier(1, &barrier);
    }

    //=============================================================================
    // D3D12Fence Implementation
    //=============================================================================
    D3D12Fence::D3D12Fence(ID3D12Device* device, uint64 initialValue)
    {
        ThrowIfFailed(device->CreateFence(initialValue, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_Fence)));
        m_Event = CreateEventEx(nullptr, nullptr, 0, EVENT_ALL_ACCESS);
    }

    D3D12Fence::~D3D12Fence()
    {
        if (m_Event)
        {
            CloseHandle(m_Event);
        }
    }

    uint64 D3D12Fence::GetCompletedValue() const
    {
        return m_Fence->GetCompletedValue();
    }

    void D3D12Fence::SetEventOnCompletion(uint64 value, void* event)
    {
        HANDLE hEvent = event ? static_cast<HANDLE>(event) : m_Event;
        ThrowIfFailed(m_Fence->SetEventOnCompletion(value, hEvent));
    }

    void D3D12Fence::Wait(uint64 value)
    {
        if (m_Fence->GetCompletedValue() < value)
        {
            ThrowIfFailed(m_Fence->SetEventOnCompletion(value, m_Event));
            WaitForSingleObject(m_Event, INFINITE);
        }
    }

    //=============================================================================
    // D3D12SwapChain Implementation
    //=============================================================================
    D3D12SwapChain::D3D12SwapChain(
        ID3D12Device* device,
        IDXGIFactory4* factory,
        ID3D12CommandQueue* queue,
        const NativeWindowHandle& window,
        const SurfaceConfig& config)
        : m_Device(device)
        , m_Width(config.Width)
        , m_Height(config.Height)
        , m_BufferCount(config.BufferCount)
    {
        // Convert format
        switch (config.Format)
        {
        case SurfaceFormat::RGBA8_UNORM:
            m_BackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
            break;
        case SurfaceFormat::RGBA8_SRGB:
            m_BackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
            break;
        case SurfaceFormat::BGRA8_UNORM:
            m_BackBufferFormat = DXGI_FORMAT_B8G8R8A8_UNORM;
            break;
        case SurfaceFormat::RGB10A2_UNORM:
            m_BackBufferFormat = DXGI_FORMAT_R10G10B10A2_UNORM;
            break;
        case SurfaceFormat::RGBA16_FLOAT:
            m_BackBufferFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
            break;
        default:
            m_BackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
            break;
        }

        switch (config.DepthStencilFormat)
        {
        case DepthFormat::D24_UNORM_S8_UINT:
            m_DepthStencilFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
            break;
        case DepthFormat::D32_FLOAT:
            m_DepthStencilFormat = DXGI_FORMAT_D32_FLOAT;
            break;
        case DepthFormat::D32_FLOAT_S8_UINT:
            m_DepthStencilFormat = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
            break;
        case DepthFormat::None:
            m_DepthStencilFormat = DXGI_FORMAT_UNKNOWN;
            break;
        default:
            m_DepthStencilFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
            break;
        }

        // Create swap chain
        DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
        swapChainDesc.Width = m_Width;
        swapChainDesc.Height = m_Height;
        swapChainDesc.Format = m_BackBufferFormat;
        swapChainDesc.Stereo = FALSE;
        swapChainDesc.SampleDesc.Count = 1;
        swapChainDesc.SampleDesc.Quality = 0;
        swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        swapChainDesc.BufferCount = m_BufferCount;
        swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
        swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
        swapChainDesc.Flags = config.AllowTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;

        ComPtr<IDXGISwapChain1> swapChain1;
        ThrowIfFailed(factory->CreateSwapChainForHwnd(
            queue,
            window.hwnd,
            &swapChainDesc,
            nullptr,
            nullptr,
            &swapChain1));

        // Disable Alt+Enter fullscreen toggle
        ThrowIfFailed(factory->MakeWindowAssociation(window.hwnd, DXGI_MWA_NO_ALT_ENTER));

        ThrowIfFailed(swapChain1.As(&m_SwapChain));

        // Get descriptor sizes
        m_RtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

        // Create descriptor heaps
        D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
        rtvHeapDesc.NumDescriptors = m_BufferCount;
        rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        ThrowIfFailed(device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&m_RtvHeap)));

        if (m_DepthStencilFormat != DXGI_FORMAT_UNKNOWN)
        {
            D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
            dsvHeapDesc.NumDescriptors = 1;
            dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
            dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
            ThrowIfFailed(device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&m_DsvHeap)));
        }

        CreateRenderTargetViews();
        CreateDepthStencilBuffer();
    }

    D3D12SwapChain::~D3D12SwapChain() = default;

    uint32 D3D12SwapChain::GetCurrentBackBufferIndex() const
    {
        return m_SwapChain->GetCurrentBackBufferIndex();
    }

    void D3D12SwapChain::Resize(uint32 width, uint32 height)
    {
        if (width == 0 || height == 0)
            return;

        m_Width = width;
        m_Height = height;

        // Release back buffers
        m_BackBuffers.clear();
        m_DepthStencilBuffer.Reset();

        // Resize swap chain
        ThrowIfFailed(m_SwapChain->ResizeBuffers(
            m_BufferCount,
            m_Width, m_Height,
            m_BackBufferFormat,
            DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH));

        CreateRenderTargetViews();
        CreateDepthStencilBuffer();
    }

    void D3D12SwapChain::Present(bool vsync)
    {
        UINT syncInterval = vsync ? 1 : 0;
        UINT presentFlags = 0;
        ThrowIfFailed(m_SwapChain->Present(syncInterval, presentFlags));
    }

    void* D3D12SwapChain::GetCurrentBackBuffer() const
    {
        uint32 index = GetCurrentBackBufferIndex();
        return m_BackBuffers[index].Get();
    }

    void* D3D12SwapChain::GetBackBuffer(uint32 index) const
    {
        return m_BackBuffers[index].Get();
    }

    void* D3D12SwapChain::GetCurrentBackBufferRTV() const
    {
        static D3D12_CPU_DESCRIPTOR_HANDLE handle;
        uint32 index = GetCurrentBackBufferIndex();
        handle = CD3DX12_CPU_DESCRIPTOR_HANDLE(
            m_RtvHeap->GetCPUDescriptorHandleForHeapStart(),
            index,
            m_RtvDescriptorSize);
        return &handle;
    }

    void* D3D12SwapChain::GetDepthStencilView() const
    {
        if (!m_DsvHeap)
            return nullptr;

        static D3D12_CPU_DESCRIPTOR_HANDLE handle;
        handle = m_DsvHeap->GetCPUDescriptorHandleForHeapStart();
        return &handle;
    }

    void* D3D12SwapChain::GetDepthStencilBuffer() const
    {
        return m_DepthStencilBuffer.Get();
    }

    void D3D12SwapChain::CreateRenderTargetViews()
    {
        m_BackBuffers.resize(m_BufferCount);

        CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(m_RtvHeap->GetCPUDescriptorHandleForHeapStart());

        for (uint32 i = 0; i < m_BufferCount; ++i)
        {
            ThrowIfFailed(m_SwapChain->GetBuffer(i, IID_PPV_ARGS(&m_BackBuffers[i])));
            m_Device->CreateRenderTargetView(m_BackBuffers[i].Get(), nullptr, rtvHandle);
            rtvHandle.Offset(1, m_RtvDescriptorSize);
        }
    }

    void D3D12SwapChain::CreateDepthStencilBuffer()
    {
        if (m_DepthStencilFormat == DXGI_FORMAT_UNKNOWN)
            return;

        D3D12_RESOURCE_DESC depthStencilDesc = {};
        depthStencilDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        depthStencilDesc.Alignment = 0;
        depthStencilDesc.Width = m_Width;
        depthStencilDesc.Height = m_Height;
        depthStencilDesc.DepthOrArraySize = 1;
        depthStencilDesc.MipLevels = 1;
        depthStencilDesc.Format = DXGI_FORMAT_R24G8_TYPELESS;
        depthStencilDesc.SampleDesc.Count = 1;
        depthStencilDesc.SampleDesc.Quality = 0;
        depthStencilDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
        depthStencilDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

        D3D12_CLEAR_VALUE optClear = {};
        optClear.Format = m_DepthStencilFormat;
        optClear.DepthStencil.Depth = 1.0f;
        optClear.DepthStencil.Stencil = 0;

        auto heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
        ThrowIfFailed(m_Device->CreateCommittedResource(
            &heapProps,
            D3D12_HEAP_FLAG_NONE,
            &depthStencilDesc,
            D3D12_RESOURCE_STATE_DEPTH_WRITE,
            &optClear,
            IID_PPV_ARGS(&m_DepthStencilBuffer)));

        D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
        dsvDesc.Flags = D3D12_DSV_FLAG_NONE;
        dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
        dsvDesc.Format = m_DepthStencilFormat;
        dsvDesc.Texture2D.MipSlice = 0;

        m_Device->CreateDepthStencilView(
            m_DepthStencilBuffer.Get(),
            &dsvDesc,
            m_DsvHeap->GetCPUDescriptorHandleForHeapStart());
    }

    //=============================================================================
    // D3D12Device Implementation
    //=============================================================================
    D3D12Device::D3D12Device() = default;

    D3D12Device::~D3D12Device()
    {
        WaitIdle();
    }

    bool D3D12Device::Initialize(const RenderDeviceConfig& config)
    {
        m_Config = config;

        // Enable debug layer
        if (config.EnableDebugLayer)
        {
            ComPtr<ID3D12Debug> debugController;
            if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
            {
                debugController->EnableDebugLayer();

                if (config.EnableGPUValidation)
                {
                    ComPtr<ID3D12Debug1> debugController1;
                    if (SUCCEEDED(debugController.As(&debugController1)))
                    {
                        debugController1->SetEnableGPUBasedValidation(TRUE);
                    }
                }
            }
        }

        if (!CreateDXGIFactory())
            return false;

        if (!SelectAdapter(config))
            return false;

        if (!CreateDevice())
            return false;

        CreateCommandQueues();
        QueryDescriptorSizes();

        return true;
    }

    bool D3D12Device::CreateDXGIFactory()
    {
        UINT dxgiFactoryFlags = 0;
        if (m_Config.EnableDebugLayer)
        {
            dxgiFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
        }

        HRESULT hr = CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(&m_DxgiFactory));
        return SUCCEEDED(hr);
    }

    bool D3D12Device::SelectAdapter(const RenderDeviceConfig& config)
    {
        ComPtr<IDXGIAdapter1> adapter;
        
        if (config.GPUPref == GPUPreference::Software)
        {
            // Use WARP adapter
            ThrowIfFailed(m_DxgiFactory->EnumWarpAdapter(IID_PPV_ARGS(&m_Adapter)));
        }
        else
        {
            // Enumerate adapters
            std::vector<ComPtr<IDXGIAdapter1>> adapters;
            for (UINT i = 0; m_DxgiFactory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i)
            {
                DXGI_ADAPTER_DESC1 desc;
                adapter->GetDesc1(&desc);

                // Skip software adapters
                if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
                    continue;

                // Check if adapter supports D3D12
                if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, 
                    __uuidof(ID3D12Device), nullptr)))
                {
                    adapters.push_back(adapter);
                }
            }

            if (adapters.empty())
                return false;

            // Select adapter based on preference
            switch (config.GPUPref)
            {
            case GPUPreference::HighPerformance:
                // Select adapter with most dedicated video memory
                {
                    uint64 maxMemory = 0;
                    for (const auto& a : adapters)
                    {
                        DXGI_ADAPTER_DESC1 desc;
                        a->GetDesc1(&desc);
                        if (desc.DedicatedVideoMemory > maxMemory)
                        {
                            maxMemory = desc.DedicatedVideoMemory;
                            m_Adapter = a;
                        }
                    }
                }
                break;

            case GPUPreference::LowPower:
                // Select adapter with least dedicated video memory (likely integrated)
                {
                    uint64 minMemory = UINT64_MAX;
                    for (const auto& a : adapters)
                    {
                        DXGI_ADAPTER_DESC1 desc;
                        a->GetDesc1(&desc);
                        if (desc.DedicatedVideoMemory < minMemory)
                        {
                            minMemory = desc.DedicatedVideoMemory;
                            m_Adapter = a;
                        }
                    }
                }
                break;

            case GPUPreference::Specific:
                if (config.PreferredAdapterIndex < adapters.size())
                {
                    m_Adapter = adapters[config.PreferredAdapterIndex];
                }
                else
                {
                    m_Adapter = adapters[0];
                }
                break;

            default:
                m_Adapter = adapters[0];
                break;
            }
        }

        // Fill GPU info
        if (m_Adapter)
        {
            DXGI_ADAPTER_DESC1 desc;
            m_Adapter->GetDesc1(&desc);

            m_GPUInfo.Name = desc.Description;
            m_GPUInfo.DedicatedVideoMemory = desc.DedicatedVideoMemory;
            m_GPUInfo.DedicatedSystemMemory = desc.DedicatedSystemMemory;
            m_GPUInfo.SharedSystemMemory = desc.SharedSystemMemory;
            m_GPUInfo.VendorId = desc.VendorId;
            m_GPUInfo.DeviceId = desc.DeviceId;
            m_GPUInfo.IsDiscrete = desc.DedicatedVideoMemory > 0;
        }

        return m_Adapter != nullptr;
    }

    bool D3D12Device::CreateDevice()
    {
        HRESULT hr = D3D12CreateDevice(
            m_Adapter.Get(),
            D3D_FEATURE_LEVEL_11_0,
            IID_PPV_ARGS(&m_Device));

        return SUCCEEDED(hr);
    }

    void D3D12Device::CreateCommandQueues()
    {
        m_GraphicsQueue = MakeUnique<D3D12CommandQueue>(m_Device.Get(), CommandQueueType::Graphics);
        
        if (m_Config.Threading.UseAsyncCompute)
        {
            m_ComputeQueue = MakeUnique<D3D12CommandQueue>(m_Device.Get(), CommandQueueType::Compute);
        }
        
        if (m_Config.Threading.UseAsyncTransfer)
        {
            m_CopyQueue = MakeUnique<D3D12CommandQueue>(m_Device.Get(), CommandQueueType::Copy);
        }
    }

    void D3D12Device::QueryDescriptorSizes()
    {
        m_RtvDescriptorSize = m_Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        m_DsvDescriptorSize = m_Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
        m_CbvSrvUavDescriptorSize = m_Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        m_SamplerDescriptorSize = m_Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    }

    UniquePtr<IRHISwapChain> D3D12Device::CreateSwapChain(
        const NativeWindowHandle& window,
        const SurfaceConfig& config)
    {
        return MakeUnique<D3D12SwapChain>(
            m_Device.Get(),
            m_DxgiFactory.Get(),
            m_GraphicsQueue->GetNativeQueue(),
            window,
            config);
    }

    UniquePtr<IRHICommandList> D3D12Device::CreateCommandList(CommandQueueType type)
    {
        return MakeUnique<D3D12CommandList>(m_Device.Get(), type);
    }

    UniquePtr<IRHIFence> D3D12Device::CreateFence(uint64 initialValue)
    {
        return MakeUnique<D3D12Fence>(m_Device.Get(), initialValue);
    }

    void D3D12Device::WaitIdle()
    {
        if (m_GraphicsQueue)
        {
            auto fence = CreateFence(0);
            m_GraphicsQueue->Signal(fence.get(), 1);
            fence->Wait(1);
        }
    }

    uint32 D3D12Device::GetDescriptorSize(uint32 type) const
    {
        switch (type)
        {
        case D3D12_DESCRIPTOR_HEAP_TYPE_RTV:
            return m_RtvDescriptorSize;
        case D3D12_DESCRIPTOR_HEAP_TYPE_DSV:
            return m_DsvDescriptorSize;
        case D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV:
            return m_CbvSrvUavDescriptorSize;
        case D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER:
            return m_SamplerDescriptorSize;
        default:
            return 0;
        }
    }

    //=============================================================================
    // D3D12 GPU Enumeration
    //=============================================================================
    std::vector<GPUInfo> EnumerateD3D12GPUs()
    {
        std::vector<GPUInfo> gpus;

        ComPtr<IDXGIFactory4> factory;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
            return gpus;

        ComPtr<IDXGIAdapter1> adapter;
        for (UINT i = 0; factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i)
        {
            DXGI_ADAPTER_DESC1 desc;
            adapter->GetDesc1(&desc);

            if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
                continue;

            if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0,
                __uuidof(ID3D12Device), nullptr)))
            {
                GPUInfo info;
                info.Name = desc.Description;
                info.DedicatedVideoMemory = desc.DedicatedVideoMemory;
                info.DedicatedSystemMemory = desc.DedicatedSystemMemory;
                info.SharedSystemMemory = desc.SharedSystemMemory;
                info.VendorId = desc.VendorId;
                info.DeviceId = desc.DeviceId;
                info.AdapterIndex = i;
                info.IsDiscrete = desc.DedicatedVideoMemory > 0;

                gpus.push_back(info);
            }
        }

        return gpus;
    }

} // namespace Framework
