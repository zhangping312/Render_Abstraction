//***************************************************************************************
// RHIContext.cpp
// 
// RHI Context implementation - provides API-agnostic rendering interface
//***************************************************************************************

#include "RHI/RHIContext.hpp"
#include "RHI/RHIDevice.hpp"
#include "RHI/Renderer.hpp"
#include "RHI/D3D12/D3D12Device.hpp"
#include "Graphics/D3D12Helpers.hpp"

namespace Framework
{
    //=============================================================================
    // D3D12RHIContext - DirectX 12 implementation of IRHIContext
    //=============================================================================
    class D3D12RHIContext : public IRHIContext
    {
    public:
        D3D12RHIContext(IRHIDevice* device, RenderTarget* renderTarget)
            : m_Device(device)
            , m_RenderTarget(renderTarget)
        {
            // Get D3D12 device
            if (device && device->GetAPI() == RenderAPI::DirectX12)
            {
                auto* d3d12Device = static_cast<D3D12Device*>(device);
                m_D3DDevice = d3d12Device->GetNativeDevice();

                // Create command allocator and command list
                ThrowIfFailed(m_D3DDevice->CreateCommandAllocator(
                    D3D12_COMMAND_LIST_TYPE_DIRECT,
                    IID_PPV_ARGS(&m_CommandAllocator)));

                ThrowIfFailed(m_D3DDevice->CreateCommandList(
                    0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                    m_CommandAllocator.Get(), nullptr,
                    IID_PPV_ARGS(&m_CommandList)));

                m_CommandList->Close();

                // Create fence
                ThrowIfFailed(m_D3DDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_Fence)));

                // Get command queue
                auto* queue = device->GetGraphicsQueue();
                if (queue)
                {
                    m_CommandQueue = static_cast<D3D12CommandQueue*>(queue)->GetNativeQueue();
                }
            }
        }

        ~D3D12RHIContext() override
        {
            FlushCommandQueue();
        }

        //-------------------------------------------------------------------------
        // Resource Creation
        //-------------------------------------------------------------------------
        RHIShaderHandle CreateShader(const ShaderDesc& desc) override
        {
            // Compile shader
            ComPtr<ID3DBlob> shaderBlob;
            const char* target = nullptr;
            switch (desc.Stage)
            {
            case ShaderStage::Vertex:   target = "vs_5_0"; break;
            case ShaderStage::Pixel:    target = "ps_5_0"; break;
            case ShaderStage::Geometry: target = "gs_5_0"; break;
            case ShaderStage::Hull:     target = "hs_5_0"; break;
            case ShaderStage::Domain:   target = "ds_5_0"; break;
            case ShaderStage::Compute:  target = "cs_5_0"; break;
            }

            shaderBlob = D3DUtil::CompileShader(desc.FilePath, nullptr, desc.EntryPoint.c_str(), target);
            if (!shaderBlob) return InvalidShaderHandle;

            // Store shader blob
            uint64 handle = m_NextShaderHandle++;
            m_Shaders[handle] = shaderBlob;
            return handle;
        }

        void DestroyShader(RHIShaderHandle handle) override
        {
            m_Shaders.erase(handle);
        }

        RHIBufferHandle CreateBuffer(const BufferDesc& desc) override
        {
            ComPtr<ID3D12Resource> buffer;
            ComPtr<ID3D12Resource> uploadBuffer;

            if (desc.InitialData && !desc.Dynamic)
            {
                // Reset command list before recording
                ThrowIfFailed(m_CommandAllocator->Reset());
                ThrowIfFailed(m_CommandList->Reset(m_CommandAllocator.Get(), nullptr));

                // Create default buffer with initial data
                buffer = D3DUtil::CreateDefaultBuffer(
                    m_D3DDevice,
                    m_CommandList.Get(),
                    desc.InitialData,
                    desc.SizeInBytes,
                    uploadBuffer);

                // Execute and wait
                ExecuteAndWait();
            }
            else
            {
                // Create upload buffer (dynamic)
                auto heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
                auto bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(desc.SizeInBytes);

                ThrowIfFailed(m_D3DDevice->CreateCommittedResource(
                    &heapProps,
                    D3D12_HEAP_FLAG_NONE,
                    &bufferDesc,
                    D3D12_RESOURCE_STATE_GENERIC_READ,
                    nullptr,
                    IID_PPV_ARGS(&buffer)));

                if (desc.InitialData)
                {
                    void* mappedData = nullptr;
                    buffer->Map(0, nullptr, &mappedData);
                    memcpy(mappedData, desc.InitialData, desc.SizeInBytes);
                    buffer->Unmap(0, nullptr);
                }
            }

            uint64 handle = m_NextBufferHandle++;
            BufferInfo info;
            info.Buffer = buffer;
            info.UploadBuffer = uploadBuffer;
            info.Desc = desc;
            m_Buffers[handle] = info;
            return handle;
        }

        void DestroyBuffer(RHIBufferHandle handle) override
        {
            m_Buffers.erase(handle);
        }

        void UpdateBuffer(RHIBufferHandle handle, const void* data, uint32 size, uint32 offset) override
        {
            auto it = m_Buffers.find(handle);
            if (it == m_Buffers.end()) return;

            auto& info = it->second;
            if (info.Desc.Dynamic)
            {
                void* mappedData = nullptr;
                info.Buffer->Map(0, nullptr, &mappedData);
                memcpy(static_cast<uint8*>(mappedData) + offset, data, size);
                info.Buffer->Unmap(0, nullptr);
            }
        }

        RHITextureHandle CreateTexture(const TextureDesc& desc) override
        {
            // TODO: Implement texture creation
            return InvalidTextureHandle;
        }

        RHITextureHandle LoadTexture(const TextureLoadDesc& desc) override
        {
            // TODO: Implement texture loading
            return InvalidTextureHandle;
        }

        void DestroyTexture(RHITextureHandle handle) override
        {
            m_Textures.erase(handle);
        }

        RHIPipelineHandle CreatePipeline(const PipelineStateDesc& desc) override
        {
            // Create root signature
            CD3DX12_ROOT_PARAMETER rootParams[1];
            CD3DX12_DESCRIPTOR_RANGE cbvTable;
            cbvTable.Init(D3D12_DESCRIPTOR_RANGE_TYPE_CBV, 1, 0);
            rootParams[0].InitAsDescriptorTable(1, &cbvTable);

            CD3DX12_ROOT_SIGNATURE_DESC rootSigDesc(1, rootParams, 0, nullptr,
                D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

            ComPtr<ID3DBlob> serializedRootSig;
            ComPtr<ID3DBlob> errorBlob;
            D3D12SerializeRootSignature(&rootSigDesc, D3D_ROOT_SIGNATURE_VERSION_1,
                &serializedRootSig, &errorBlob);

            ComPtr<ID3D12RootSignature> rootSig;
            m_D3DDevice->CreateRootSignature(0, serializedRootSig->GetBufferPointer(),
                serializedRootSig->GetBufferSize(), IID_PPV_ARGS(&rootSig));

            // Compile shaders
            auto vsBlob = D3DUtil::CompileShader(desc.VertexShader.FilePath, nullptr,
                desc.VertexShader.EntryPoint.c_str(), "vs_5_0");
            auto psBlob = D3DUtil::CompileShader(desc.PixelShader.FilePath, nullptr,
                desc.PixelShader.EntryPoint.c_str(), "ps_5_0");

            // Build input layout
            std::vector<D3D12_INPUT_ELEMENT_DESC> inputLayout;
            for (const auto& attr : desc.VertexLayout.Attributes)
            {
                D3D12_INPUT_ELEMENT_DESC elem = {};
                elem.SemanticName = attr.SemanticName.c_str();
                elem.SemanticIndex = attr.SemanticIndex;
                elem.Format = ConvertFormat(attr.Format);
                elem.InputSlot = 0;
                elem.AlignedByteOffset = attr.Offset;
                elem.InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
                elem.InstanceDataStepRate = 0;
                inputLayout.push_back(elem);
            }

            // Create PSO
            D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
            psoDesc.InputLayout = { inputLayout.data(), static_cast<UINT>(inputLayout.size()) };
            psoDesc.pRootSignature = rootSig.Get();
            psoDesc.VS = { vsBlob->GetBufferPointer(), vsBlob->GetBufferSize() };
            psoDesc.PS = { psBlob->GetBufferPointer(), psBlob->GetBufferSize() };
            psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
            psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
            psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
            psoDesc.SampleMask = UINT_MAX;
            psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
            psoDesc.NumRenderTargets = 1;
            psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
            psoDesc.SampleDesc.Count = 1;
            psoDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

            ComPtr<ID3D12PipelineState> pso;
            ThrowIfFailed(m_D3DDevice->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));

            // Create CBV heap
            D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
            heapDesc.NumDescriptors = 1;
            heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
            heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
            ComPtr<ID3D12DescriptorHeap> cbvHeap;
            m_D3DDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&cbvHeap));

            uint64 handle = m_NextPipelineHandle++;
            PipelineInfo info;
            info.PSO = pso;
            info.RootSignature = rootSig;
            info.CbvHeap = cbvHeap;
            info.InputLayout = inputLayout;
            m_Pipelines[handle] = info;
            return handle;
        }

        void DestroyPipeline(RHIPipelineHandle handle) override
        {
            m_Pipelines.erase(handle);
        }

        //-------------------------------------------------------------------------
        // Rendering Commands
        //-------------------------------------------------------------------------
        void BeginFrame() override
        {
            ThrowIfFailed(m_CommandAllocator->Reset());
            ThrowIfFailed(m_CommandList->Reset(m_CommandAllocator.Get(), nullptr));

            // Transition back buffer to render target
            if (m_RenderTarget && m_RenderTarget->SwapChain)
            {
                auto* backBuffer = static_cast<ID3D12Resource*>(m_RenderTarget->SwapChain->GetCurrentBackBuffer());
                auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer,
                    D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
                m_CommandList->ResourceBarrier(1, &barrier);
            }

            // Set viewport and scissor
            if (m_RenderTarget)
            {
                D3D12_VIEWPORT viewport;
                viewport.TopLeftX = m_RenderTarget->ViewportRect.X;
                viewport.TopLeftY = m_RenderTarget->ViewportRect.Y;
                viewport.Width = m_RenderTarget->ViewportRect.Width;
                viewport.Height = m_RenderTarget->ViewportRect.Height;
                viewport.MinDepth = 0.0f;
                viewport.MaxDepth = 1.0f;
                m_CommandList->RSSetViewports(1, &viewport);

                D3D12_RECT scissor;
                scissor.left = m_RenderTarget->Scissor.Left;
                scissor.top = m_RenderTarget->Scissor.Top;
                scissor.right = m_RenderTarget->Scissor.Right;
                scissor.bottom = m_RenderTarget->Scissor.Bottom;
                m_CommandList->RSSetScissorRects(1, &scissor);
            }
        }

        void EndFrame() override
        {
            // Transition back buffer to present
            if (m_RenderTarget && m_RenderTarget->SwapChain)
            {
                auto* backBuffer = static_cast<ID3D12Resource*>(m_RenderTarget->SwapChain->GetCurrentBackBuffer());
                auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer,
                    D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
                m_CommandList->ResourceBarrier(1, &barrier);
            }

            ThrowIfFailed(m_CommandList->Close());

            ID3D12CommandList* cmdLists[] = { m_CommandList.Get() };
            m_CommandQueue->ExecuteCommandLists(1, cmdLists);
        }

        void Clear(float r, float g, float b, float a) override
        {
            if (m_RenderTarget && m_RenderTarget->SwapChain)
            {
                float clearColor[] = { r, g, b, a };
                auto* rtv = static_cast<D3D12_CPU_DESCRIPTOR_HANDLE*>(m_RenderTarget->SwapChain->GetCurrentBackBufferRTV());
                if (rtv)
                {
                    m_CommandList->ClearRenderTargetView(*rtv, clearColor, 0, nullptr);
                }
            }
        }

        void ClearDepth(float depth, uint8 stencil) override
        {
            if (m_RenderTarget && m_RenderTarget->SwapChain)
            {
                auto* dsv = static_cast<D3D12_CPU_DESCRIPTOR_HANDLE*>(m_RenderTarget->SwapChain->GetDepthStencilView());
                if (dsv)
                {
                    m_CommandList->ClearDepthStencilView(*dsv,
                        D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, depth, stencil, 0, nullptr);
                }

                // Set render targets
                auto* rtv = static_cast<D3D12_CPU_DESCRIPTOR_HANDLE*>(m_RenderTarget->SwapChain->GetCurrentBackBufferRTV());
                if (rtv && dsv)
                {
                    m_CommandList->OMSetRenderTargets(1, rtv, true, dsv);
                }
            }
        }

        void SetPipeline(RHIPipelineHandle pipeline) override
        {
            auto it = m_Pipelines.find(pipeline);
            if (it == m_Pipelines.end()) return;

            auto& info = it->second;
            m_CommandList->SetPipelineState(info.PSO.Get());
            m_CommandList->SetGraphicsRootSignature(info.RootSignature.Get());

            ID3D12DescriptorHeap* heaps[] = { info.CbvHeap.Get() };
            m_CommandList->SetDescriptorHeaps(1, heaps);

            m_CurrentPipeline = pipeline;
        }

        void SetVertexBuffer(RHIBufferHandle buffer) override
        {
            auto it = m_Buffers.find(buffer);
            if (it == m_Buffers.end()) return;

            auto& info = it->second;
            D3D12_VERTEX_BUFFER_VIEW vbv;
            vbv.BufferLocation = info.Buffer->GetGPUVirtualAddress();
            vbv.SizeInBytes = info.Desc.SizeInBytes;
            vbv.StrideInBytes = info.Desc.StrideInBytes;
            m_CommandList->IASetVertexBuffers(0, 1, &vbv);
            m_CommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        }

        void SetIndexBuffer(RHIBufferHandle buffer, bool use16Bit) override
        {
            auto it = m_Buffers.find(buffer);
            if (it == m_Buffers.end()) return;

            auto& info = it->second;
            D3D12_INDEX_BUFFER_VIEW ibv;
            ibv.BufferLocation = info.Buffer->GetGPUVirtualAddress();
            ibv.SizeInBytes = info.Desc.SizeInBytes;
            ibv.Format = use16Bit ? DXGI_FORMAT_R16_UINT : DXGI_FORMAT_R32_UINT;
            m_CommandList->IASetIndexBuffer(&ibv);
        }

        void SetConstantBuffer(uint32 slot, RHIBufferHandle buffer) override
        {
            auto bufIt = m_Buffers.find(buffer);
            auto pipeIt = m_Pipelines.find(m_CurrentPipeline);
            if (bufIt == m_Buffers.end() || pipeIt == m_Pipelines.end()) return;

            auto& bufInfo = bufIt->second;
            auto& pipeInfo = pipeIt->second;

            // Create CBV
            D3D12_CONSTANT_BUFFER_VIEW_DESC cbvDesc;
            cbvDesc.BufferLocation = bufInfo.Buffer->GetGPUVirtualAddress();
            cbvDesc.SizeInBytes = (bufInfo.Desc.SizeInBytes + 255) & ~255;
            m_D3DDevice->CreateConstantBufferView(&cbvDesc, pipeInfo.CbvHeap->GetCPUDescriptorHandleForHeapStart());

            m_CommandList->SetGraphicsRootDescriptorTable(slot, pipeInfo.CbvHeap->GetGPUDescriptorHandleForHeapStart());
        }

        void SetTexture(uint32 slot, RHITextureHandle texture) override
        {
            // TODO: Implement
        }

        void SetWorldMatrix(const Matrix4x4& world) override { m_World = world; }
        void SetViewMatrix(const Matrix4x4& view) override { m_View = view; }
        void SetProjectionMatrix(const Matrix4x4& proj) override { m_Proj = proj; }

        void Draw(uint32 vertexCount, uint32 startVertex) override
        {
            m_CommandList->DrawInstanced(vertexCount, 1, startVertex, 0);
        }

        void DrawIndexed(uint32 indexCount, uint32 startIndex, int32 baseVertex) override
        {
            m_CommandList->DrawIndexedInstanced(indexCount, 1, startIndex, baseVertex, 0);
        }

        void DrawInstanced(uint32 vertexCount, uint32 instanceCount, uint32 startVertex, uint32 startInstance) override
        {
            m_CommandList->DrawInstanced(vertexCount, instanceCount, startVertex, startInstance);
        }

        void DrawIndexedInstanced(uint32 indexCount, uint32 instanceCount, uint32 startIndex, int32 baseVertex, uint32 startInstance) override
        {
            m_CommandList->DrawIndexedInstanced(indexCount, instanceCount, startIndex, baseVertex, startInstance);
        }

        void Submit(const DrawCommand& cmd) override
        {
            SetPipeline(cmd.Pipeline);
            SetVertexBuffer(cmd.VertexBuffer);
            SetIndexBuffer(cmd.IndexBuffer, false);
            for (uint32 i = 0; i < cmd.ConstantBuffers.size(); ++i)
            {
                SetConstantBuffer(i, cmd.ConstantBuffers[i]);
            }
            DrawIndexedInstanced(cmd.IndexCount, cmd.InstanceCount, cmd.StartIndex, cmd.BaseVertex, cmd.StartInstance);
        }

        void Present(bool vsync) override
        {
            if (m_RenderTarget && m_RenderTarget->SwapChain)
            {
                m_RenderTarget->SwapChain->Present(vsync);
            }
            FlushCommandQueue();
        }

        void SetViewport(float x, float y, float width, float height, float minDepth, float maxDepth) override
        {
            D3D12_VIEWPORT vp = { x, y, width, height, minDepth, maxDepth };
            m_CommandList->RSSetViewports(1, &vp);
        }

        void SetScissor(int32 left, int32 top, int32 right, int32 bottom) override
        {
            D3D12_RECT rect = { left, top, right, bottom };
            m_CommandList->RSSetScissorRects(1, &rect);
        }

        RenderAPI GetAPI() const override { return RenderAPI::DirectX12; }
        uint32 GetBackBufferWidth() const override { return m_RenderTarget ? m_RenderTarget->SwapChain->GetWidth() : 0; }
        uint32 GetBackBufferHeight() const override { return m_RenderTarget ? m_RenderTarget->SwapChain->GetHeight() : 0; }

    private:
        void FlushCommandQueue()
        {
            m_CurrentFence++;
            m_CommandQueue->Signal(m_Fence.Get(), m_CurrentFence);
            if (m_Fence->GetCompletedValue() < m_CurrentFence)
            {
                HANDLE event = CreateEventEx(nullptr, nullptr, false, EVENT_ALL_ACCESS);
                m_Fence->SetEventOnCompletion(m_CurrentFence, event);
                WaitForSingleObject(event, INFINITE);
                CloseHandle(event);
            }
        }

        void ExecuteAndWait()
        {
            ThrowIfFailed(m_CommandList->Close());
            ID3D12CommandList* cmdLists[] = { m_CommandList.Get() };
            m_CommandQueue->ExecuteCommandLists(1, cmdLists);
            FlushCommandQueue();
            // Keep command list closed after execution
            // Caller should Reset before recording new commands
        }

        DXGI_FORMAT ConvertFormat(VertexAttributeFormat format)
        {
            switch (format)
            {
            case VertexAttributeFormat::Float:  return DXGI_FORMAT_R32_FLOAT;
            case VertexAttributeFormat::Float2: return DXGI_FORMAT_R32G32_FLOAT;
            case VertexAttributeFormat::Float3: return DXGI_FORMAT_R32G32B32_FLOAT;
            case VertexAttributeFormat::Float4: return DXGI_FORMAT_R32G32B32A32_FLOAT;
            default: return DXGI_FORMAT_UNKNOWN;
            }
        }

    private:
        IRHIDevice* m_Device = nullptr;
        RenderTarget* m_RenderTarget = nullptr;

        ID3D12Device* m_D3DDevice = nullptr;
        ID3D12CommandQueue* m_CommandQueue = nullptr;
        ComPtr<ID3D12CommandAllocator> m_CommandAllocator;
        ComPtr<ID3D12GraphicsCommandList> m_CommandList;
        ComPtr<ID3D12Fence> m_Fence;
        uint64 m_CurrentFence = 0;

        // Resource storage
        struct BufferInfo
        {
            ComPtr<ID3D12Resource> Buffer;
            ComPtr<ID3D12Resource> UploadBuffer;
            BufferDesc Desc;
        };

        struct PipelineInfo
        {
            ComPtr<ID3D12PipelineState> PSO;
            ComPtr<ID3D12RootSignature> RootSignature;
            ComPtr<ID3D12DescriptorHeap> CbvHeap;
            std::vector<D3D12_INPUT_ELEMENT_DESC> InputLayout;
        };

        std::unordered_map<uint64, ComPtr<ID3DBlob>> m_Shaders;
        std::unordered_map<uint64, BufferInfo> m_Buffers;
        std::unordered_map<uint64, ComPtr<ID3D12Resource>> m_Textures;
        std::unordered_map<uint64, PipelineInfo> m_Pipelines;

        uint64 m_NextShaderHandle = 1;
        uint64 m_NextBufferHandle = 1;
        uint64 m_NextTextureHandle = 1;
        uint64 m_NextPipelineHandle = 1;

        RHIPipelineHandle m_CurrentPipeline = InvalidPipelineHandle;

        Matrix4x4 m_World;
        Matrix4x4 m_View;
        Matrix4x4 m_Proj;
    };

    //=============================================================================
    // Factory
    //=============================================================================
    UniquePtr<IRHIContext> CreateRHIContext(IRHIDevice* device, RenderTarget* renderTarget)
    {
        if (!device || !renderTarget)
            return nullptr;

        switch (device->GetAPI())
        {
        case RenderAPI::DirectX12:
            return MakeUnique<D3D12RHIContext>(device, renderTarget);

        case RenderAPI::Vulkan:
            // TODO: Implement VulkanRHIContext
            return nullptr;

        default:
            return nullptr;
        }
    }

} // namespace Framework
