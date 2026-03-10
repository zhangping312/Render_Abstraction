//***************************************************************************************
// Level_Ch06_Box_RHI.cpp
// 
// RHI版本的Box Demo - 代码非常简洁！
// 不需要知道底层是D3D12还是Vulkan，RHI会自动处理。
// 使用平台无关的数学库。
//***************************************************************************************

#include "Levels/Level_Ch06_Box_RHI.hpp"
#include "Core/Application.hpp"
#include "Platform/Window.hpp"

#ifdef HAS_IMGUI
#include <imgui.h>
#endif

namespace Framework
{
    void Level_Ch06_Box_RHI::OnLoad(Application* app)
    {
        LevelRHI::OnLoad(app);
        BuildResources();
    }

    void Level_Ch06_Box_RHI::OnUnload()
    {
        auto* ctx = GetContext();
        if (ctx)
        {
            ctx->DestroyPipeline(m_Pipeline);
            ctx->DestroyBuffer(m_VertexBuffer);
            ctx->DestroyBuffer(m_IndexBuffer);
            ctx->DestroyBuffer(m_ConstantBuffer);
        }

        m_Pipeline = InvalidPipelineHandle;
        m_VertexBuffer = InvalidBufferHandle;
        m_IndexBuffer = InvalidBufferHandle;
        m_ConstantBuffer = InvalidBufferHandle;

        LevelRHI::OnUnload();
    }

    void Level_Ch06_Box_RHI::BuildResources()
    {
        auto* ctx = GetContext();
        if (!ctx) return;

        //-------------------------------------------------------------------------
        // 1. 创建Pipeline - 只需要提供Shader路径和顶点布局
        //-------------------------------------------------------------------------
        PipelineStateDesc psoDesc;
        
        // Vertex Shader
        psoDesc.VertexShader.FilePath = L"Assets/Shaders/color.hlsl";
        psoDesc.VertexShader.EntryPoint = "VS";
        psoDesc.VertexShader.Stage = ShaderStage::Vertex;

        // Pixel Shader
        psoDesc.PixelShader.FilePath = L"Assets/Shaders/color.hlsl";
        psoDesc.PixelShader.EntryPoint = "PS";
        psoDesc.PixelShader.Stage = ShaderStage::Pixel;

        // Vertex Layout: Position + Color
        psoDesc.VertexLayout = CreatePositionColorLayout();

        // 使用默认的光栅化、深度测试、混合状态
        // RHI会自动设置合理的默认值

        m_Pipeline = ctx->CreatePipeline(psoDesc);

        //-------------------------------------------------------------------------
        // 2. 创建Mesh - 使用辅助函数创建Box
        //-------------------------------------------------------------------------
        MeshData boxMesh = CreateBoxMesh();
        auto buffers = CreateMeshBuffers(boxMesh);
        m_VertexBuffer = buffers.VertexBuffer;
        m_IndexBuffer = buffers.IndexBuffer;
        m_IndexCount = buffers.IndexCount;

        //-------------------------------------------------------------------------
        // 3. 创建常量Buffer
        //-------------------------------------------------------------------------
        m_ConstantBuffer = CreateConstantBuffer<ObjectConstants>();
    }

    void Level_Ch06_Box_RHI::OnResize(uint32 width, uint32 height)
    {
        // 更新投影矩阵 - 使用平台无关的数学库
        m_Proj = Matrix4x4::PerspectiveFovLH(0.25f * Math::Pi, GetAspectRatio(), 1.0f, 1000.0f);
    }

    void Level_Ch06_Box_RHI::Update(const GameTimer& timer)
    {
        // 计算相机位置 (球坐标转笛卡尔坐标)
        float x = m_Radius * Math::Sin(m_Phi) * Math::Cos(m_Theta);
        float z = m_Radius * Math::Sin(m_Phi) * Math::Sin(m_Theta);
        float y = m_Radius * Math::Cos(m_Phi);

        // 构建View矩阵 - 使用平台无关的数学库
        Vector3 pos(x, y, z);
        Vector3 target = Vector3::Zero;
        Vector3 up = Vector3::Up;

        m_View = Matrix4x4::LookAtLH(pos, target, up);

        // 计算WorldViewProj矩阵
        Matrix4x4 worldViewProj = m_World * m_View * m_Proj;

        // 更新常量Buffer - 转置矩阵以匹配HLSL的列主序
        ObjectConstants objConstants;
        objConstants.WorldViewProj = worldViewProj.Transposed();
        UpdateConstantBuffer(m_ConstantBuffer, objConstants);
    }

    void Level_Ch06_Box_RHI::Render(const GameTimer& timer)
    {
        auto* ctx = GetContext();
        if (!ctx) return;

        //-------------------------------------------------------------------------
        // 渲染流程 - 就这么简单！
        //-------------------------------------------------------------------------
        
        // 1. 开始帧
        ctx->BeginFrame();

        // 2. 清屏
        ctx->Clear(0.69f, 0.77f, 0.87f);  // LightSteelBlue
        ctx->ClearDepth();

        // 3. 设置渲染状态
        ctx->SetPipeline(m_Pipeline);
        ctx->SetVertexBuffer(m_VertexBuffer);
        ctx->SetIndexBuffer(m_IndexBuffer);
        ctx->SetConstantBuffer(0, m_ConstantBuffer);

        // 4. 绘制
        ctx->DrawIndexed(m_IndexCount);

        // 5. 结束帧并Present
        ctx->EndFrame();
        ctx->Present();
    }

    void Level_Ch06_Box_RHI::OnGUI()
    {
#ifdef HAS_IMGUI
        ImGui::Begin("Chapter 6: Box Demo (RHI)");
        ImGui::Text("This is the RHI version - API agnostic!");
        ImGui::Text("Using platform-independent math library.");
        ImGui::Separator();
        ImGui::Text("Controls:");
        ImGui::BulletText("Left mouse: Rotate camera");
        ImGui::BulletText("Right mouse: Zoom in/out");
        ImGui::Separator();
        ImGui::SliderFloat("Theta", &m_Theta, 0.0f, Math::TwoPi);
        ImGui::SliderFloat("Phi", &m_Phi, 0.1f, Math::Pi - 0.1f);
        ImGui::SliderFloat("Radius", &m_Radius, 3.0f, 15.0f);
        ImGui::End();
#endif
    }

    void Level_Ch06_Box_RHI::OnMouseDown(int button, int x, int y)
    {
        m_LastMousePos.x = x;
        m_LastMousePos.y = y;
    }

    void Level_Ch06_Box_RHI::OnMouseUp(int button, int x, int y)
    {
        // Nothing needed
    }

    void Level_Ch06_Box_RHI::OnMouseMove(int x, int y)
    {
        auto* window = m_App->GetMainWindow();
        if (!window) return;
        
        const auto& mouseState = window->GetMouseState();
        
        if (mouseState.Buttons[static_cast<int>(MouseButton::Left)])
        {
            float dx = Math::ToRadians(0.25f * static_cast<float>(x - m_LastMousePos.x));
            float dy = Math::ToRadians(0.25f * static_cast<float>(y - m_LastMousePos.y));

            m_Theta += dx;
            m_Phi += dy;
            m_Phi = Math::Clamp(m_Phi, 0.1f, Math::Pi - 0.1f);
        }
        else if (mouseState.Buttons[static_cast<int>(MouseButton::Right)])
        {
            float dx = 0.005f * static_cast<float>(x - m_LastMousePos.x);
            float dy = 0.005f * static_cast<float>(y - m_LastMousePos.y);

            m_Radius += dx - dy;
            m_Radius = Math::Clamp(m_Radius, 3.0f, 15.0f);
        }

        m_LastMousePos.x = x;
        m_LastMousePos.y = y;
    }

} // namespace Framework
