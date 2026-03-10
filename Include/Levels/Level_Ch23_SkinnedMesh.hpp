//***************************************************************************************
// Level_Ch23_SkinnedMesh.hpp
// 
// Chapter 23: Character Animation - Skeletal Animation (Skinned Mesh)
// RHI Version - Fully API-agnostic implementation with platform-independent math
//***************************************************************************************

#pragma once

#include "Level/LevelRHI.hpp"
#include "Math/Math.hpp"

namespace Framework
{
    class Level_Ch23_SkinnedMesh : public LevelRHI
    {
    public:
        Level_Ch23_SkinnedMesh() = default;
        ~Level_Ch23_SkinnedMesh() override = default;

        void OnLoad(Application* app) override;
        void OnUnload() override;
        void OnResize(uint32 width, uint32 height) override;
        void Update(const GameTimer& timer) override;
        void Render(const GameTimer& timer) override;
        void OnGUI() override;
        void OnMouseDown(int button, int x, int y) override;
        void OnMouseUp(int button, int x, int y) override;
        void OnMouseMove(int x, int y) override;
        void OnKeyDown(KeyCode key) override;

        LEVEL_CLASS_TYPE(Level_Ch23_SkinnedMesh)
        const char* GetDescription() const override 
        { return "Chapter 23: Skeletal animation and skinned mesh rendering (RHI)"; }

    private:
        void BuildResources();
        void BuildPipelines();
        void BuildGeometry();
        void LoadTextures();

    private:
        //-------------------------------------------------------------------------
        // RHI Resources
        //-------------------------------------------------------------------------
        
        // Pipelines
        RHIPipelineHandle m_OpaquePipeline = InvalidPipelineHandle;
        RHIPipelineHandle m_SkyPipeline = InvalidPipelineHandle;

        // Geometry buffers
        RHIBufferHandle m_ShapeVertexBuffer = InvalidBufferHandle;
        RHIBufferHandle m_ShapeIndexBuffer = InvalidBufferHandle;
        uint32 m_ShapeIndexCount = 0;

        // Constant buffers
        RHIBufferHandle m_PassCB = InvalidBufferHandle;
        RHIBufferHandle m_ObjectCB = InvalidBufferHandle;

        // Textures
        RHITextureHandle m_BricksTex = InvalidTextureHandle;
        RHITextureHandle m_StoneTex = InvalidTextureHandle;
        RHITextureHandle m_TileTex = InvalidTextureHandle;
        RHITextureHandle m_DefaultTex = InvalidTextureHandle;
        RHITextureHandle m_SkyCubeMap = InvalidTextureHandle;

        //-------------------------------------------------------------------------
        // Submesh info for different objects
        //-------------------------------------------------------------------------
        struct SubmeshInfo
        {
            uint32 IndexCount;
            uint32 StartIndex;
            int32 BaseVertex;
        };

        SubmeshInfo m_BoxSubmesh;
        SubmeshInfo m_GridSubmesh;
        SubmeshInfo m_SphereSubmesh;
        SubmeshInfo m_CylinderSubmesh;
        SubmeshInfo m_SkySubmesh;

        //-------------------------------------------------------------------------
        // Constant buffer data structures - Platform-independent math types
        //-------------------------------------------------------------------------
        struct PassConstants
        {
            Matrix4x4 View;
            Matrix4x4 InvView;
            Matrix4x4 Proj;
            Matrix4x4 InvProj;
            Matrix4x4 ViewProj;
            Matrix4x4 InvViewProj;
            Vector3 EyePosW;
            float Pad1;
            Vector2 RenderTargetSize;
            Vector2 InvRenderTargetSize;
            float NearZ;
            float FarZ;
            float TotalTime;
            float DeltaTime;
            Vector4 AmbientLight;
            // Simplified: just one directional light
            Vector3 LightDirection;
            float Pad2;
            Vector3 LightStrength;
            float Pad3;
        };

        struct ObjectConstants
        {
            Matrix4x4 World;
            Matrix4x4 TexTransform;
            Vector4 DiffuseAlbedo;
            Vector3 FresnelR0;
            float Roughness;
            int MaterialIndex;
            int Pad1, Pad2, Pad3;
        };

        //-------------------------------------------------------------------------
        // Camera state - Simplified camera implementation
        //-------------------------------------------------------------------------
        Vector3 m_CameraPosition = Vector3(0.0f, 2.0f, -15.0f);
        float m_CameraPitch = 0.0f;  // Pitch angle
        float m_CameraYaw = 0.0f;    // Yaw angle
        Matrix4x4 m_ViewMatrix;
        Matrix4x4 m_ProjMatrix;

        POINT m_LastMousePos = {};

        PassConstants m_PassData;

        // Animation state
        float m_AnimationTime = 0.0f;
        bool m_AnimationPlaying = true;
    };
} // namespace Framework
