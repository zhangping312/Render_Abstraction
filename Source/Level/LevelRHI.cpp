//***************************************************************************************
// LevelRHI.cpp
//***************************************************************************************

#include "Level/LevelRHI.hpp"
#include "Core/Application.hpp"
#include "RHI/Renderer.hpp"
#include "RHI/RHIDevice.hpp"

namespace Framework
{
    LevelRHI::~LevelRHI()
    {
        m_Context.reset();
    }

    void LevelRHI::OnLoad(Application* app)
    {
        Level::OnLoad(app);

        // Create RHI context
        if (app)
        {
            auto* device = app->GetPrimaryDevice();
            auto* renderTarget = app->GetMainRenderTarget();
            if (device && renderTarget)
            {
                m_Context = CreateRHIContext(device, renderTarget);
            }
        }
    }

    void LevelRHI::OnUnload()
    {
        m_Context.reset();
        Level::OnUnload();
    }

    RHIShaderHandle LevelRHI::CreateVertexShader(const std::wstring& path, const std::string& entry)
    {
        if (!m_Context) return InvalidShaderHandle;

        ShaderDesc desc;
        desc.FilePath = path;
        desc.EntryPoint = entry;
        desc.Stage = ShaderStage::Vertex;
        return m_Context->CreateShader(desc);
    }

    RHIShaderHandle LevelRHI::CreatePixelShader(const std::wstring& path, const std::string& entry)
    {
        if (!m_Context) return InvalidShaderHandle;

        ShaderDesc desc;
        desc.FilePath = path;
        desc.EntryPoint = entry;
        desc.Stage = ShaderStage::Pixel;
        return m_Context->CreateShader(desc);
    }

    LevelRHI::MeshBuffers LevelRHI::CreateMeshBuffers(const MeshData& mesh)
    {
        MeshBuffers result = {};
        if (!m_Context) return result;

        // Create vertex buffer
        BufferDesc vbDesc;
        vbDesc.Usage = BufferUsage::Vertex;
        vbDesc.SizeInBytes = static_cast<uint32>(mesh.VertexData.size());
        vbDesc.StrideInBytes = mesh.VertexLayout.Stride;
        vbDesc.InitialData = mesh.VertexData.data();
        result.VertexBuffer = m_Context->CreateBuffer(vbDesc);

        // Create index buffer
        BufferDesc ibDesc;
        ibDesc.Usage = BufferUsage::Index;
        if (mesh.Use16BitIndices)
        {
            ibDesc.SizeInBytes = static_cast<uint32>(mesh.Indices16.size() * sizeof(uint16));
            ibDesc.InitialData = mesh.Indices16.data();
            result.Use16BitIndices = true;
        }
        else
        {
            ibDesc.SizeInBytes = static_cast<uint32>(mesh.Indices32.size() * sizeof(uint32));
            ibDesc.InitialData = mesh.Indices32.data();
            result.Use16BitIndices = false;
        }
        result.IndexBuffer = m_Context->CreateBuffer(ibDesc);
        result.IndexCount = mesh.IndexCount;

        return result;
    }

    VertexLayoutDesc LevelRHI::CreatePositionLayout()
    {
        VertexLayoutDesc layout;
        layout.Attributes.push_back({ "POSITION", 0, VertexAttributeFormat::Float3, 0 });
        layout.Stride = 12; // 3 floats
        return layout;
    }

    VertexLayoutDesc LevelRHI::CreatePositionColorLayout()
    {
        VertexLayoutDesc layout;
        layout.Attributes.push_back({ "POSITION", 0, VertexAttributeFormat::Float3, 0 });
        layout.Attributes.push_back({ "COLOR", 0, VertexAttributeFormat::Float4, 12 });
        layout.Stride = 28; // 3 + 4 floats
        return layout;
    }

    VertexLayoutDesc LevelRHI::CreatePositionNormalTexLayout()
    {
        VertexLayoutDesc layout;
        layout.Attributes.push_back({ "POSITION", 0, VertexAttributeFormat::Float3, 0 });
        layout.Attributes.push_back({ "NORMAL", 0, VertexAttributeFormat::Float3, 12 });
        layout.Attributes.push_back({ "TEXCOORD", 0, VertexAttributeFormat::Float2, 24 });
        layout.Stride = 32; // 3 + 3 + 2 floats
        return layout;
    }

    MeshData LevelRHI::CreateBoxMesh()
    {
        MeshData mesh;

        // Position + Color vertex format
        struct Vertex
        {
            DirectX::XMFLOAT3 Pos;
            DirectX::XMFLOAT4 Color;
        };

        std::array<Vertex, 8> vertices =
        {
            Vertex{{ -1.0f, -1.0f, -1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }},  // White
            Vertex{{ -1.0f, +1.0f, -1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }},  // Black
            Vertex{{ +1.0f, +1.0f, -1.0f }, { 1.0f, 0.0f, 0.0f, 1.0f }},  // Red
            Vertex{{ +1.0f, -1.0f, -1.0f }, { 0.0f, 1.0f, 0.0f, 1.0f }},  // Green
            Vertex{{ -1.0f, -1.0f, +1.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }},  // Blue
            Vertex{{ -1.0f, +1.0f, +1.0f }, { 1.0f, 1.0f, 0.0f, 1.0f }},  // Yellow
            Vertex{{ +1.0f, +1.0f, +1.0f }, { 0.0f, 1.0f, 1.0f, 1.0f }},  // Cyan
            Vertex{{ +1.0f, -1.0f, +1.0f }, { 1.0f, 0.0f, 1.0f, 1.0f }}   // Magenta
        };

        std::array<uint16, 36> indices =
        {
            // front face
            0, 1, 2, 0, 2, 3,
            // back face
            4, 6, 5, 4, 7, 6,
            // left face
            4, 5, 1, 4, 1, 0,
            // right face
            3, 2, 6, 3, 6, 7,
            // top face
            1, 5, 6, 1, 6, 2,
            // bottom face
            4, 0, 3, 4, 3, 7
        };

        // Copy vertex data
        mesh.VertexData.resize(vertices.size() * sizeof(Vertex));
        memcpy(mesh.VertexData.data(), vertices.data(), mesh.VertexData.size());

        // Copy index data
        mesh.Indices16.assign(indices.begin(), indices.end());
        mesh.Use16BitIndices = true;

        // Set layout
        mesh.VertexLayout = CreatePositionColorLayout();
        mesh.VertexCount = static_cast<uint32>(vertices.size());
        mesh.IndexCount = static_cast<uint32>(indices.size());

        return mesh;
    }

    MeshData LevelRHI::CreateSphereMesh(uint32 slices, uint32 stacks)
    {
        MeshData mesh;
        // TODO: Implement sphere mesh generation
        return mesh;
    }

    MeshData LevelRHI::CreateGridMesh(float width, float depth, uint32 m, uint32 n)
    {
        MeshData mesh;
        // TODO: Implement grid mesh generation
        return mesh;
    }

} // namespace Framework
