//***************************************************************************************
// LevelRHI.hpp
// 
// Base class for API-agnostic levels using RHI abstraction.
// Level只需要提供资源数据，RHI负责处理多API。
// 
// 使用方式:
//   class MyLevel : public LevelRHI
//   {
//       void OnLoad(Application* app) override
//       {
//           LevelRHI::OnLoad(app);
//           
//           // 创建Shader - RHI会为所有Renderer编译
//           ShaderDesc vs;
//           vs.FilePath = L"Assets/Shaders/color.hlsl";
//           vs.EntryPoint = "VS";
//           vs.Stage = ShaderStage::Vertex;
//           m_VertexShader = GetContext()->CreateShader(vs);
//           
//           // 创建Mesh
//           MeshData mesh = CreateBoxMesh();
//           m_VertexBuffer = GetContext()->CreateBuffer({...});
//       }
//       
//       void Render(const GameTimer& timer) override
//       {
//           auto* ctx = GetContext();
//           ctx->BeginFrame();
//           ctx->Clear(0.1f, 0.1f, 0.2f);
//           ctx->SetPipeline(m_Pipeline);
//           ctx->SetVertexBuffer(m_VertexBuffer);
//           ctx->DrawIndexed(36);
//           ctx->Present();
//       }
//   };
//***************************************************************************************

#pragma once

#include "Level.hpp"
#include "RHI/RHIContext.hpp"
#include "RHI/RHIResources.hpp"

namespace Framework
{
    //=============================================================================
    // LevelRHI - API无关的Level基类
    //=============================================================================
    class LevelRHI : public Level
    {
    public:
        LevelRHI() = default;
        virtual ~LevelRHI();

        //-------------------------------------------------------------------------
        // Lifecycle
        //-------------------------------------------------------------------------
        void OnLoad(Application* app) override;
        void OnUnload() override;

    protected:
        //-------------------------------------------------------------------------
        // RHI Context Access
        //-------------------------------------------------------------------------
        IRHIContext* GetContext() const { return m_Context.get(); }

        //-------------------------------------------------------------------------
        // Convenience Methods for Resource Creation
        //-------------------------------------------------------------------------
        
        // 创建简单的顶点Shader
        RHIShaderHandle CreateVertexShader(const std::wstring& path, const std::string& entry = "VS");
        
        // 创建简单的像素Shader
        RHIShaderHandle CreatePixelShader(const std::wstring& path, const std::string& entry = "PS");

        // 从MeshData创建顶点和索引Buffer
        struct MeshBuffers
        {
            RHIBufferHandle VertexBuffer;
            RHIBufferHandle IndexBuffer;
            uint32 IndexCount;
            bool Use16BitIndices;
        };
        MeshBuffers CreateMeshBuffers(const MeshData& mesh);

        // 创建常量Buffer
        template<typename T>
        RHIBufferHandle CreateConstantBuffer()
        {
            BufferDesc desc;
            desc.Usage = BufferUsage::Constant;
            desc.SizeInBytes = sizeof(T);
            desc.Dynamic = true;
            return GetContext()->CreateBuffer(desc);
        }

        // 更新常量Buffer
        template<typename T>
        void UpdateConstantBuffer(RHIBufferHandle buffer, const T& data)
        {
            GetContext()->UpdateBuffer(buffer, &data, sizeof(T));
        }

        //-------------------------------------------------------------------------
        // Helper: Create Standard Vertex Layouts
        //-------------------------------------------------------------------------
        
        // Position only
        static VertexLayoutDesc CreatePositionLayout();
        
        // Position + Color
        static VertexLayoutDesc CreatePositionColorLayout();
        
        // Position + Normal + TexCoord
        static VertexLayoutDesc CreatePositionNormalTexLayout();

        //-------------------------------------------------------------------------
        // Helper: Create Standard Mesh Data
        //-------------------------------------------------------------------------
        static MeshData CreateBoxMesh();
        static MeshData CreateSphereMesh(uint32 slices = 20, uint32 stacks = 20);
        static MeshData CreateGridMesh(float width, float depth, uint32 m, uint32 n);

    private:
        UniquePtr<IRHIContext> m_Context;
    };

} // namespace Framework
