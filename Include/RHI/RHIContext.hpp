//***************************************************************************************
// RHIContext.hpp
// 
// RHI Rendering Context - API-agnostic rendering interface.
// Level通过这个接口进行渲染，不需要知道底层是D3D12还是Vulkan。
//***************************************************************************************

#pragma once

#include "RHIResources.hpp"
#include "Math/Math.hpp"

namespace Framework
{
    // Forward declarations
    class IRHIDevice;
    struct RenderTarget;

    //=============================================================================
    // IRHIContext - 渲染上下文接口
    // Level通过这个接口进行所有渲染操作
    //=============================================================================
    class IRHIContext
    {
    public:
        virtual ~IRHIContext() = default;

        //-------------------------------------------------------------------------
        // Resource Creation - Level提供描述，RHI创建资源
        //-------------------------------------------------------------------------
        
        // 创建Shader
        virtual RHIShaderHandle CreateShader(const ShaderDesc& desc) = 0;
        virtual void DestroyShader(RHIShaderHandle handle) = 0;

        // 创建Buffer
        virtual RHIBufferHandle CreateBuffer(const BufferDesc& desc) = 0;
        virtual void DestroyBuffer(RHIBufferHandle handle) = 0;
        virtual void UpdateBuffer(RHIBufferHandle handle, const void* data, uint32 size, uint32 offset = 0) = 0;

        // 创建Texture
        virtual RHITextureHandle CreateTexture(const TextureDesc& desc) = 0;
        virtual RHITextureHandle LoadTexture(const TextureLoadDesc& desc) = 0;
        virtual void DestroyTexture(RHITextureHandle handle) = 0;

        // 创建Pipeline
        virtual RHIPipelineHandle CreatePipeline(const PipelineStateDesc& desc) = 0;
        virtual void DestroyPipeline(RHIPipelineHandle handle) = 0;

        //-------------------------------------------------------------------------
        // Rendering Commands - 简化的渲染API
        //-------------------------------------------------------------------------

        // 开始/结束帧
        virtual void BeginFrame() = 0;
        virtual void EndFrame() = 0;

        // 清屏
        virtual void Clear(float r, float g, float b, float a = 1.0f) = 0;
        virtual void ClearDepth(float depth = 1.0f, uint8 stencil = 0) = 0;

        // 设置渲染状态
        virtual void SetPipeline(RHIPipelineHandle pipeline) = 0;
        virtual void SetVertexBuffer(RHIBufferHandle buffer) = 0;
        virtual void SetIndexBuffer(RHIBufferHandle buffer, bool use16Bit = false) = 0;
        virtual void SetConstantBuffer(uint32 slot, RHIBufferHandle buffer) = 0;
        virtual void SetTexture(uint32 slot, RHITextureHandle texture) = 0;

        // 设置变换矩阵 (便捷方法)
        virtual void SetWorldMatrix(const Matrix4x4& world) = 0;
        virtual void SetViewMatrix(const Matrix4x4& view) = 0;
        virtual void SetProjectionMatrix(const Matrix4x4& proj) = 0;

        // 绘制
        virtual void Draw(uint32 vertexCount, uint32 startVertex = 0) = 0;
        virtual void DrawIndexed(uint32 indexCount, uint32 startIndex = 0, int32 baseVertex = 0) = 0;
        virtual void DrawInstanced(uint32 vertexCount, uint32 instanceCount, uint32 startVertex = 0, uint32 startInstance = 0) = 0;
        virtual void DrawIndexedInstanced(uint32 indexCount, uint32 instanceCount, uint32 startIndex = 0, int32 baseVertex = 0, uint32 startInstance = 0) = 0;

        // 提交绘制命令
        virtual void Submit(const DrawCommand& cmd) = 0;

        // Present
        virtual void Present(bool vsync = true) = 0;

        //-------------------------------------------------------------------------
        // Viewport and Scissor
        //-------------------------------------------------------------------------
        virtual void SetViewport(float x, float y, float width, float height, float minDepth = 0.0f, float maxDepth = 1.0f) = 0;
        virtual void SetScissor(int32 left, int32 top, int32 right, int32 bottom) = 0;

        //-------------------------------------------------------------------------
        // Query
        //-------------------------------------------------------------------------
        virtual RenderAPI GetAPI() const = 0;
        virtual uint32 GetBackBufferWidth() const = 0;
        virtual uint32 GetBackBufferHeight() const = 0;
    };

    //=============================================================================
    // Factory function
    //=============================================================================
    UniquePtr<IRHIContext> CreateRHIContext(IRHIDevice* device, RenderTarget* renderTarget);

} // namespace Framework
