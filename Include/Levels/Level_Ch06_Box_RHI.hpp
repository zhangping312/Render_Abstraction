//***************************************************************************************
// Level_Ch06_Box_RHI.hpp
// 
// Chapter 6: Drawing in Direct3D - Box Demo (RHI Version)
// 
// 这是使用RHI抽象的版本，Level不知道底层是D3D12还是Vulkan。
// 代码非常简洁，只关心资源和渲染逻辑。
// 使用平台无关的数学库。
//***************************************************************************************

#pragma once

#include "Level/LevelRHI.hpp"
#include "Math/Math.hpp"

namespace Framework
{
    class Level_Ch06_Box_RHI : public LevelRHI
    {
    public:
        Level_Ch06_Box_RHI() = default;
        ~Level_Ch06_Box_RHI() override = default;

        void OnLoad(Application* app) override;
        void OnUnload() override;
        void OnResize(uint32 width, uint32 height) override;

        void Update(const GameTimer& timer) override;
        void Render(const GameTimer& timer) override;
        void OnGUI() override;

        void OnMouseDown(int button, int x, int y) override;
        void OnMouseUp(int button, int x, int y) override;
        void OnMouseMove(int x, int y) override;

        LEVEL_CLASS_TYPE(Level_Ch06_Box_RHI)
        
        const char* GetDescription() const override 
        { 
            return "Chapter 6: Box Demo (RHI Version) - API-agnostic rendering"; 
        }

    private:
        // 常量Buffer数据 - 使用平台无关的Matrix4x4
        struct ObjectConstants
        {
            Matrix4x4 WorldViewProj;
        };

        void BuildResources();

    private:
        // RHI资源句柄 - 不透明，不知道底层实现
        RHIPipelineHandle   m_Pipeline = InvalidPipelineHandle;
        RHIBufferHandle     m_VertexBuffer = InvalidBufferHandle;
        RHIBufferHandle     m_IndexBuffer = InvalidBufferHandle;
        RHIBufferHandle     m_ConstantBuffer = InvalidBufferHandle;
        uint32              m_IndexCount = 0;

        // 变换矩阵 - 使用平台无关的类型
        Matrix4x4 m_World;
        Matrix4x4 m_View;
        Matrix4x4 m_Proj;

        // 相机参数
        float m_Theta  = 1.5f * Math::Pi;
        float m_Phi    = Math::QuarterPi;
        float m_Radius = 5.0f;

        POINT m_LastMousePos = {};
    };

} // namespace Framework
