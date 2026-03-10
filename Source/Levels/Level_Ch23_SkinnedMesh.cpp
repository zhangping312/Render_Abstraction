//***************************************************************************************
// Level_Ch23_SkinnedMesh.cpp
// 
// Chapter 23: Character Animation - Skeletal Animation
// RHI版本 - 完全API无关的实现，使用平台无关的数学库
// 
// Note: This is a simplified version showing basic scene rendering.
// Full skeletal animation requires:
// - M3D file loader for skinned meshes
// - Bone hierarchy and animation clip system
// - Skinning vertex shader with bone matrices
//***************************************************************************************

#include "Levels/Level_Ch23_SkinnedMesh.hpp"
#include "Core/Application.hpp"
#include "Platform/Window.hpp"
#include "Graphics/GeometryGenerator.hpp"

#ifdef HAS_IMGUI
#include <imgui.h>
#endif

namespace Framework
{
    void Level_Ch23_SkinnedMesh::OnLoad(Application* app)
    {
        LevelRHI::OnLoad(app);

        m_CameraPosition = Vector3(0.0f, 2.0f, -15.0f);
        m_CameraPitch = 0.0f;
        m_CameraYaw = 0.0f;

        BuildResources();
    }

    void Level_Ch23_SkinnedMesh::OnUnload()
    {
        auto* ctx = GetContext();
        if (ctx)
        {
            // Destroy pipelines
            ctx->DestroyPipeline(m_OpaquePipeline);
            ctx->DestroyPipeline(m_SkyPipeline);

            // Destroy buffers
            ctx->DestroyBuffer(m_ShapeVertexBuffer);
            ctx->DestroyBuffer(m_ShapeIndexBuffer);
            ctx->DestroyBuffer(m_PassCB);
            ctx->DestroyBuffer(m_ObjectCB);

            // Destroy textures
            ctx->DestroyTexture(m_BricksTex);
            ctx->DestroyTexture(m_StoneTex);
            ctx->DestroyTexture(m_TileTex);
            ctx->DestroyTexture(m_DefaultTex);
            ctx->DestroyTexture(m_SkyCubeMap);
        }

        // Reset handles
        m_OpaquePipeline = InvalidPipelineHandle;
        m_SkyPipeline = InvalidPipelineHandle;
        m_ShapeVertexBuffer = InvalidBufferHandle;
        m_ShapeIndexBuffer = InvalidBufferHandle;
        m_PassCB = InvalidBufferHandle;
        m_ObjectCB = InvalidBufferHandle;
        m_BricksTex = InvalidTextureHandle;
        m_StoneTex = InvalidTextureHandle;
        m_TileTex = InvalidTextureHandle;
        m_DefaultTex = InvalidTextureHandle;
        m_SkyCubeMap = InvalidTextureHandle;

        LevelRHI::OnUnload();
    }

    void Level_Ch23_SkinnedMesh::BuildResources()
    {
        LoadTextures();
        BuildGeometry();
        BuildPipelines();

        // Create constant buffers
        m_PassCB = CreateConstantBuffer<PassConstants>();
        m_ObjectCB = CreateConstantBuffer<ObjectConstants>();
    }

    void Level_Ch23_SkinnedMesh::LoadTextures()
    {
        auto* ctx = GetContext();
        if (!ctx) return;

        // Load 2D textures
        TextureLoadDesc loadDesc;
        loadDesc.GenerateMips = true;

        loadDesc.FilePath = L"Assets/Textures/bricks.dds";
        m_BricksTex = ctx->LoadTexture(loadDesc);

        loadDesc.FilePath = L"Assets/Textures/stone.dds";
        m_StoneTex = ctx->LoadTexture(loadDesc);

        loadDesc.FilePath = L"Assets/Textures/tile.dds";
        m_TileTex = ctx->LoadTexture(loadDesc);

        loadDesc.FilePath = L"Assets/Textures/white1x1.dds";
        m_DefaultTex = ctx->LoadTexture(loadDesc);

        // Load cube map for sky
        loadDesc.FilePath = L"Assets/Textures/desertcube1024.dds";
        m_SkyCubeMap = ctx->LoadTexture(loadDesc);
    }

    void Level_Ch23_SkinnedMesh::BuildGeometry()
    {
        auto* ctx = GetContext();
        if (!ctx) return;

        GeometryGenerator geoGen;
        GeometryGenerator::MeshData box = geoGen.CreateBox(1.0f, 1.0f, 1.0f, 3);
        GeometryGenerator::MeshData grid = geoGen.CreateGrid(20.0f, 30.0f, 60, 40);
        GeometryGenerator::MeshData sphere = geoGen.CreateSphere(0.5f, 20, 20);
        GeometryGenerator::MeshData cylinder = geoGen.CreateCylinder(0.5f, 0.3f, 3.0f, 20, 20);
        GeometryGenerator::MeshData skySphere = geoGen.CreateSphere(5000.0f, 20, 20);

        // Calculate offsets
        uint32 boxVertexOffset = 0;
        uint32 gridVertexOffset = (uint32)box.Vertices.size();
        uint32 sphereVertexOffset = gridVertexOffset + (uint32)grid.Vertices.size();
        uint32 cylinderVertexOffset = sphereVertexOffset + (uint32)sphere.Vertices.size();
        uint32 skyVertexOffset = cylinderVertexOffset + (uint32)cylinder.Vertices.size();

        uint32 boxIndexOffset = 0;
        uint32 gridIndexOffset = (uint32)box.Indices32.size();
        uint32 sphereIndexOffset = gridIndexOffset + (uint32)grid.Indices32.size();
        uint32 cylinderIndexOffset = sphereIndexOffset + (uint32)sphere.Indices32.size();
        uint32 skyIndexOffset = cylinderIndexOffset + (uint32)cylinder.Indices32.size();

        // Store submesh info
        m_BoxSubmesh = { (uint32)box.Indices32.size(), boxIndexOffset, (int32)boxVertexOffset };
        m_GridSubmesh = { (uint32)grid.Indices32.size(), gridIndexOffset, (int32)gridVertexOffset };
        m_SphereSubmesh = { (uint32)sphere.Indices32.size(), sphereIndexOffset, (int32)sphereVertexOffset };
        m_CylinderSubmesh = { (uint32)cylinder.Indices32.size(), cylinderIndexOffset, (int32)cylinderVertexOffset };
        m_SkySubmesh = { (uint32)skySphere.Indices32.size(), skyIndexOffset, (int32)skyVertexOffset };

        // Build combined vertex buffer
        // Vertex format: Position(3) + Normal(3) + TexCoord(2) + Tangent(3) = 11 floats = 44 bytes
        struct TangentVertex
        {
            Vector3 Pos;
            Vector3 Normal;
            Vector2 TexC;
            Vector3 TangentU;
        };

        auto totalVertexCount = box.Vertices.size() + grid.Vertices.size() + 
                                sphere.Vertices.size() + cylinder.Vertices.size() + 
                                skySphere.Vertices.size();
        std::vector<TangentVertex> vertices(totalVertexCount);

        uint32 k = 0;
        auto copyVertices = [&](const GeometryGenerator::MeshData& mesh) {
            for (size_t i = 0; i < mesh.Vertices.size(); ++i, ++k)
            {
                vertices[k].Pos = Vector3(mesh.Vertices[i].Position.x, mesh.Vertices[i].Position.y, mesh.Vertices[i].Position.z);
                vertices[k].Normal = Vector3(mesh.Vertices[i].Normal.x, mesh.Vertices[i].Normal.y, mesh.Vertices[i].Normal.z);
                vertices[k].TexC = Vector2(mesh.Vertices[i].TexC.x, mesh.Vertices[i].TexC.y);
                vertices[k].TangentU = Vector3(mesh.Vertices[i].TangentU.x, mesh.Vertices[i].TangentU.y, mesh.Vertices[i].TangentU.z);
            }
        };

        copyVertices(box);
        copyVertices(grid);
        copyVertices(sphere);
        copyVertices(cylinder);
        copyVertices(skySphere);

        // Build combined index buffer
        std::vector<uint32> indices;
        indices.insert(indices.end(), box.Indices32.begin(), box.Indices32.end());
        indices.insert(indices.end(), grid.Indices32.begin(), grid.Indices32.end());
        indices.insert(indices.end(), sphere.Indices32.begin(), sphere.Indices32.end());
        indices.insert(indices.end(), cylinder.Indices32.begin(), cylinder.Indices32.end());
        indices.insert(indices.end(), skySphere.Indices32.begin(), skySphere.Indices32.end());

        m_ShapeIndexCount = (uint32)indices.size();

        // Create vertex buffer
        BufferDesc vbDesc;
        vbDesc.Usage = BufferUsage::Vertex;
        vbDesc.SizeInBytes = (uint32)(vertices.size() * sizeof(TangentVertex));
        vbDesc.StrideInBytes = sizeof(TangentVertex);
        vbDesc.InitialData = vertices.data();
        m_ShapeVertexBuffer = ctx->CreateBuffer(vbDesc);

        // Create index buffer
        BufferDesc ibDesc;
        ibDesc.Usage = BufferUsage::Index;
        ibDesc.SizeInBytes = (uint32)(indices.size() * sizeof(uint32));
        ibDesc.InitialData = indices.data();
        m_ShapeIndexBuffer = ctx->CreateBuffer(ibDesc);
    }

    void Level_Ch23_SkinnedMesh::BuildPipelines()
    {
        auto* ctx = GetContext();
        if (!ctx) return;

        //-------------------------------------------------------------------------
        // Vertex Layout: Position + Normal + TexCoord + Tangent
        //-------------------------------------------------------------------------
        VertexLayoutDesc vertexLayout;
        vertexLayout.Stride = 44; // 11 floats * 4 bytes

        vertexLayout.Attributes = {
            { "POSITION", 0, VertexAttributeFormat::Float3, 0 },
            { "NORMAL",   0, VertexAttributeFormat::Float3, 12 },
            { "TEXCOORD", 0, VertexAttributeFormat::Float2, 24 },
            { "TANGENT",  0, VertexAttributeFormat::Float3, 32 }
        };

        //-------------------------------------------------------------------------
        // Opaque Pipeline
        //-------------------------------------------------------------------------
        PipelineStateDesc opaquePsoDesc;
        
        opaquePsoDesc.VertexShader.FilePath = L"Assets/Shaders/Ch23/Default.hlsl";
        opaquePsoDesc.VertexShader.EntryPoint = "VS";
        opaquePsoDesc.VertexShader.Stage = ShaderStage::Vertex;

        opaquePsoDesc.PixelShader.FilePath = L"Assets/Shaders/Ch23/Default.hlsl";
        opaquePsoDesc.PixelShader.EntryPoint = "PS";
        opaquePsoDesc.PixelShader.Stage = ShaderStage::Pixel;

        opaquePsoDesc.VertexLayout = vertexLayout;
        opaquePsoDesc.Topology = PrimitiveTopology::TriangleList;

        // Default rasterizer, depth, blend states
        opaquePsoDesc.Rasterizer.Cull = CullMode::Back;
        opaquePsoDesc.DepthStencil.DepthEnable = true;
        opaquePsoDesc.DepthStencil.DepthWriteEnable = true;
        opaquePsoDesc.DepthStencil.DepthFunc = CompareFunc::Less;

        m_OpaquePipeline = ctx->CreatePipeline(opaquePsoDesc);

        //-------------------------------------------------------------------------
        // Sky Pipeline
        //-------------------------------------------------------------------------
        PipelineStateDesc skyPsoDesc;
        
        skyPsoDesc.VertexShader.FilePath = L"Assets/Shaders/Ch23/Sky.hlsl";
        skyPsoDesc.VertexShader.EntryPoint = "VS";
        skyPsoDesc.VertexShader.Stage = ShaderStage::Vertex;

        skyPsoDesc.PixelShader.FilePath = L"Assets/Shaders/Ch23/Sky.hlsl";
        skyPsoDesc.PixelShader.EntryPoint = "PS";
        skyPsoDesc.PixelShader.Stage = ShaderStage::Pixel;

        skyPsoDesc.VertexLayout = vertexLayout;
        skyPsoDesc.Topology = PrimitiveTopology::TriangleList;

        // Sky specific: no culling, depth test <= (draw at far plane)
        skyPsoDesc.Rasterizer.Cull = CullMode::None;
        skyPsoDesc.DepthStencil.DepthEnable = true;
        skyPsoDesc.DepthStencil.DepthWriteEnable = true;
        skyPsoDesc.DepthStencil.DepthFunc = CompareFunc::LessEqual;

        m_SkyPipeline = ctx->CreatePipeline(skyPsoDesc);
    }

    void Level_Ch23_SkinnedMesh::OnResize(uint32 width, uint32 height)
    {
        m_ProjMatrix = Matrix4x4::PerspectiveFovLH(0.25f * Math::Pi, GetAspectRatio(), 1.0f, 1000.0f);
    }

    void Level_Ch23_SkinnedMesh::Update(const GameTimer& timer)
    {
        // Update animation time
        if (m_AnimationPlaying)
        {
            m_AnimationTime += timer.DeltaTime();
        }

        // Build view matrix from camera state
        // Calculate forward direction from pitch and yaw
        Vector3 forward;
        forward.x = Math::Cos(m_CameraPitch) * Math::Sin(m_CameraYaw);
        forward.y = Math::Sin(m_CameraPitch);
        forward.z = Math::Cos(m_CameraPitch) * Math::Cos(m_CameraYaw);
        forward.Normalize();

        Vector3 target = m_CameraPosition + forward;
        m_ViewMatrix = Matrix4x4::LookAtLH(m_CameraPosition, target, Vector3::Up);

        // Calculate matrices
        Matrix4x4 viewProj = m_ViewMatrix * m_ProjMatrix;
        Matrix4x4 invView = m_ViewMatrix.Inverse();
        Matrix4x4 invProj = m_ProjMatrix.Inverse();
        Matrix4x4 invViewProj = viewProj.Inverse();

        // Update pass constants - transpose for HLSL column-major
        m_PassData.View = m_ViewMatrix.Transposed();
        m_PassData.InvView = invView.Transposed();
        m_PassData.Proj = m_ProjMatrix.Transposed();
        m_PassData.InvProj = invProj.Transposed();
        m_PassData.ViewProj = viewProj.Transposed();
        m_PassData.InvViewProj = invViewProj.Transposed();
        m_PassData.EyePosW = m_CameraPosition;
        m_PassData.RenderTargetSize = Vector2((float)m_App->GetClientWidth(), (float)m_App->GetClientHeight());
        m_PassData.InvRenderTargetSize = Vector2(1.0f / m_App->GetClientWidth(), 1.0f / m_App->GetClientHeight());
        m_PassData.NearZ = 1.0f;
        m_PassData.FarZ = 1000.0f;
        m_PassData.TotalTime = timer.TotalTime();
        m_PassData.DeltaTime = timer.DeltaTime();
        m_PassData.AmbientLight = Vector4(0.25f, 0.25f, 0.35f, 1.0f);
        m_PassData.LightDirection = Vector3(0.57735f, -0.57735f, 0.57735f);
        m_PassData.LightStrength = Vector3(0.8f, 0.8f, 0.7f);

        UpdateConstantBuffer(m_PassCB, m_PassData);
    }

    void Level_Ch23_SkinnedMesh::Render(const GameTimer& timer)
    {
        auto* ctx = GetContext();
        if (!ctx) return;

        // Begin frame
        ctx->BeginFrame();

        // Clear
        ctx->Clear(0.1f, 0.1f, 0.15f);
        ctx->ClearDepth();

        // Set common state
        ctx->SetVertexBuffer(m_ShapeVertexBuffer);
        ctx->SetIndexBuffer(m_ShapeIndexBuffer, false); // 32-bit indices
        ctx->SetConstantBuffer(1, m_PassCB);

        //-------------------------------------------------------------------------
        // Draw opaque objects
        //-------------------------------------------------------------------------
        ctx->SetPipeline(m_OpaquePipeline);
        ctx->SetTexture(0, m_TileTex);

        // Draw character (sphere placeholder)
        {
            ObjectConstants objData;
            Matrix4x4 world = Matrix4x4::Scaling(2.0f, 2.0f, 2.0f) * Matrix4x4::Translation(0.0f, 1.0f, 0.0f);
            objData.World = world.Transposed();
            objData.TexTransform = Matrix4x4::Identity().Transposed();
            objData.DiffuseAlbedo = Vector4(0.8f, 0.6f, 0.4f, 1.0f);
            objData.FresnelR0 = Vector3(0.05f, 0.05f, 0.05f);
            objData.Roughness = 0.5f;
            objData.MaterialIndex = 0;
            UpdateConstantBuffer(m_ObjectCB, objData);
            ctx->SetConstantBuffer(0, m_ObjectCB);
            ctx->SetTexture(0, m_DefaultTex);
            ctx->DrawIndexed(m_SphereSubmesh.IndexCount, m_SphereSubmesh.StartIndex, m_SphereSubmesh.BaseVertex);
        }

        // Draw grid (floor)
        {
            ObjectConstants objData;
            objData.World = Matrix4x4::Identity().Transposed();
            objData.TexTransform = Matrix4x4::Scaling(8.0f, 8.0f, 1.0f).Transposed();
            objData.DiffuseAlbedo = Vector4(0.9f, 0.9f, 0.9f, 1.0f);
            objData.FresnelR0 = Vector3(0.2f, 0.2f, 0.2f);
            objData.Roughness = 0.1f;
            objData.MaterialIndex = 1;
            UpdateConstantBuffer(m_ObjectCB, objData);
            ctx->SetConstantBuffer(0, m_ObjectCB);
            ctx->SetTexture(0, m_TileTex);
            ctx->DrawIndexed(m_GridSubmesh.IndexCount, m_GridSubmesh.StartIndex, m_GridSubmesh.BaseVertex);
        }

        //-------------------------------------------------------------------------
        // Draw sky
        //-------------------------------------------------------------------------
        ctx->SetPipeline(m_SkyPipeline);
        ctx->SetTexture(0, m_SkyCubeMap);

        {
            ObjectConstants objData;
            objData.World = Matrix4x4::Identity().Transposed();
            objData.TexTransform = Matrix4x4::Identity().Transposed();
            objData.DiffuseAlbedo = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
            objData.FresnelR0 = Vector3(0.1f, 0.1f, 0.1f);
            objData.Roughness = 1.0f;
            objData.MaterialIndex = 2;
            UpdateConstantBuffer(m_ObjectCB, objData);
            ctx->SetConstantBuffer(0, m_ObjectCB);
            ctx->DrawIndexed(m_SkySubmesh.IndexCount, m_SkySubmesh.StartIndex, m_SkySubmesh.BaseVertex);
        }

        // End frame and present
        ctx->EndFrame();
        ctx->Present();
    }

    void Level_Ch23_SkinnedMesh::OnGUI()
    {
#ifdef HAS_IMGUI
        ImGui::Begin("Chapter 23: Skinned Mesh (RHI)");
        ImGui::Text("Skeletal Animation Demo - RHI Version");
        ImGui::Text("Using platform-independent math library");
        ImGui::Separator();
        
        ImGui::Checkbox("Play Animation", &m_AnimationPlaying);
        ImGui::Text("Animation Time: %.2f", m_AnimationTime);
        
        if (ImGui::Button("Reset Animation"))
            m_AnimationTime = 0.0f;
            
        ImGui::Separator();
        ImGui::TextWrapped("Note: Full implementation requires:");
        ImGui::BulletText("M3D skinned mesh loader");
        ImGui::BulletText("Bone hierarchy system");
        ImGui::BulletText("Animation clip interpolation");
        ImGui::BulletText("Skinning vertex shader");
        
        ImGui::Separator();
        ImGui::Text("Controls: WASD to move, Mouse to look");
        ImGui::Text("Camera: (%.1f, %.1f, %.1f)", m_CameraPosition.x, m_CameraPosition.y, m_CameraPosition.z);
        ImGui::End();
#endif
    }

    void Level_Ch23_SkinnedMesh::OnMouseDown(int button, int x, int y)
    {
        m_LastMousePos.x = x;
        m_LastMousePos.y = y;
    }

    void Level_Ch23_SkinnedMesh::OnMouseUp(int button, int x, int y) {}

    void Level_Ch23_SkinnedMesh::OnMouseMove(int x, int y)
    {
        auto* window = m_App->GetMainWindow();
        if (!window) return;
        
        const auto& mouseState = window->GetMouseState();
        
        if (mouseState.Buttons[0])  // Left button
        {
            float dx = Math::ToRadians(0.25f * static_cast<float>(x - m_LastMousePos.x));
            float dy = Math::ToRadians(0.25f * static_cast<float>(y - m_LastMousePos.y));
            m_CameraPitch += dy;
            m_CameraYaw += dx;
            
            // Clamp pitch to avoid gimbal lock
            m_CameraPitch = Math::Clamp(m_CameraPitch, -Math::HalfPi + 0.1f, Math::HalfPi - 0.1f);
        }
        m_LastMousePos.x = x;
        m_LastMousePos.y = y;
    }

    void Level_Ch23_SkinnedMesh::OnKeyDown(KeyCode key)
    {
        const float speed = 2.5f;
        
        // Calculate forward and right vectors
        Vector3 forward;
        forward.x = Math::Cos(m_CameraPitch) * Math::Sin(m_CameraYaw);
        forward.y = 0.0f;  // Keep movement horizontal
        forward.z = Math::Cos(m_CameraPitch) * Math::Cos(m_CameraYaw);
        forward.Normalize();
        
        Vector3 right = Vector3::Cross(Vector3::Up, forward).Normalized();
        
        if (key == KeyCode::W) m_CameraPosition += forward * speed;
        if (key == KeyCode::S) m_CameraPosition -= forward * speed;
        if (key == KeyCode::A) m_CameraPosition -= right * speed;
        if (key == KeyCode::D) m_CameraPosition += right * speed;
    }

} // namespace Framework
