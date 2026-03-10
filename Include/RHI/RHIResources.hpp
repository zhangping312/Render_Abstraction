//***************************************************************************************
// RHIResources.hpp
// 
// RHI Resource abstractions - API-agnostic resource types.
// Level只需要提供数据，RHI负责创建对应API的资源。
//***************************************************************************************

#pragma once

#include "RHITypes.hpp"
#include <string>
#include <vector>

namespace Framework
{
    //=============================================================================
    // Shader Types
    //=============================================================================
    enum class ShaderStage
    {
        Vertex,
        Pixel,
        Geometry,
        Hull,
        Domain,
        Compute
    };

    // Shader源码描述 - Level提供这个，RHI负责编译
    struct ShaderDesc
    {
        std::wstring    FilePath;           // Shader文件路径
        std::string     EntryPoint;         // 入口函数名
        ShaderStage     Stage;              // Shader阶段
        std::string     SourceCode;         // 或者直接提供源码
        
        // 可选的编译宏定义
        std::vector<std::pair<std::string, std::string>> Defines;
    };

    //=============================================================================
    // Vertex Layout
    //=============================================================================
    enum class VertexAttributeFormat
    {
        Float,
        Float2,
        Float3,
        Float4,
        Int,
        Int2,
        Int3,
        Int4,
        UInt,
        UInt2,
        UInt3,
        UInt4,
        UNorm8x4,   // RGBA8
        SNorm8x4
    };

    struct VertexAttribute
    {
        std::string             SemanticName;   // "POSITION", "NORMAL", "TEXCOORD", etc.
        uint32                  SemanticIndex;  // 0, 1, 2...
        VertexAttributeFormat   Format;
        uint32                  Offset;         // Byte offset in vertex
    };

    struct VertexLayoutDesc
    {
        std::vector<VertexAttribute> Attributes;
        uint32 Stride = 0;  // Total vertex size in bytes
    };

    //=============================================================================
    // Buffer Types
    //=============================================================================
    enum class BufferUsage
    {
        Vertex,
        Index,
        Constant,
        Structured,
        Raw
    };

    // Buffer描述 - Level提供数据，RHI创建GPU资源
    struct BufferDesc
    {
        BufferUsage     Usage;
        uint32          SizeInBytes;
        uint32          StrideInBytes = 0;  // For structured buffers
        const void*     InitialData = nullptr;
        bool            Dynamic = false;    // CPU可写
    };

    //=============================================================================
    // Texture Types
    //=============================================================================
    enum class TextureFormat
    {
        RGBA8_UNORM,
        RGBA8_SRGB,
        BGRA8_UNORM,
        BGRA8_SRGB,
        R8_UNORM,
        RG8_UNORM,
        RGBA16_FLOAT,
        RGBA32_FLOAT,
        R32_FLOAT,
        D24_UNORM_S8_UINT,
        D32_FLOAT,
        BC1_UNORM,      // DXT1
        BC2_UNORM,      // DXT3
        BC3_UNORM,      // DXT5
        BC7_UNORM
    };

    enum class TextureType
    {
        Texture2D,
        TextureCube,
        Texture2DArray,
        Texture3D
    };

    struct TextureDesc
    {
        TextureType     Type = TextureType::Texture2D;
        uint32          Width = 1;
        uint32          Height = 1;
        uint32          DepthOrArraySize = 1;
        uint32          MipLevels = 1;
        TextureFormat   Format = TextureFormat::RGBA8_UNORM;
        bool            RenderTarget = false;
        bool            DepthStencil = false;
        const void*     InitialData = nullptr;
        uint32          InitialDataSize = 0;
    };

    // 从文件加载纹理
    struct TextureLoadDesc
    {
        std::wstring    FilePath;
        bool            GenerateMips = true;
        bool            ForceSRGB = false;
    };

    //=============================================================================
    // Pipeline State
    //=============================================================================
    enum class PrimitiveTopology
    {
        TriangleList,
        TriangleStrip,
        LineList,
        LineStrip,
        PointList
    };

    enum class CullMode
    {
        None,
        Front,
        Back
    };

    enum class FillMode
    {
        Solid,
        Wireframe
    };

    enum class CompareFunc
    {
        Never,
        Less,
        Equal,
        LessEqual,
        Greater,
        NotEqual,
        GreaterEqual,
        Always
    };

    enum class BlendFactor
    {
        Zero,
        One,
        SrcColor,
        InvSrcColor,
        SrcAlpha,
        InvSrcAlpha,
        DstColor,
        InvDstColor,
        DstAlpha,
        InvDstAlpha
    };

    enum class BlendOp
    {
        Add,
        Subtract,
        RevSubtract,
        Min,
        Max
    };

    struct BlendStateDesc
    {
        bool            BlendEnable = false;
        BlendFactor     SrcBlend = BlendFactor::One;
        BlendFactor     DstBlend = BlendFactor::Zero;
        BlendOp         ColorBlendOp = BlendOp::Add;
        BlendFactor     SrcBlendAlpha = BlendFactor::One;
        BlendFactor     DstBlendAlpha = BlendFactor::Zero;
        BlendOp         AlphaBlendOp = BlendOp::Add;
    };

    struct DepthStencilStateDesc
    {
        bool            DepthEnable = true;
        bool            DepthWriteEnable = true;
        CompareFunc     DepthFunc = CompareFunc::Less;
        bool            StencilEnable = false;
        // TODO: Add stencil settings if needed
    };

    struct RasterizerStateDesc
    {
        FillMode        Fill = FillMode::Solid;
        CullMode        Cull = CullMode::Back;
        bool            FrontCounterClockwise = false;
        int32           DepthBias = 0;
        float           DepthBiasClamp = 0.0f;
        float           SlopeScaledDepthBias = 0.0f;
    };

    // 完整的Pipeline描述
    struct PipelineStateDesc
    {
        // Shaders
        ShaderDesc              VertexShader;
        ShaderDesc              PixelShader;
        ShaderDesc              GeometryShader;     // Optional
        ShaderDesc              HullShader;         // Optional
        ShaderDesc              DomainShader;       // Optional

        // Vertex input
        VertexLayoutDesc        VertexLayout;

        // Fixed function state
        RasterizerStateDesc     Rasterizer;
        DepthStencilStateDesc   DepthStencil;
        BlendStateDesc          Blend;

        // Output
        PrimitiveTopology       Topology = PrimitiveTopology::TriangleList;
        std::vector<TextureFormat> RenderTargetFormats;
        TextureFormat           DepthStencilFormat = TextureFormat::D24_UNORM_S8_UINT;
        uint32                  SampleCount = 1;
    };

    //=============================================================================
    // Mesh Data - Level提供的原始数据
    //=============================================================================
    struct MeshData
    {
        std::vector<uint8>  VertexData;     // Raw vertex data
        std::vector<uint32> Indices32;      // 32-bit indices
        std::vector<uint16> Indices16;      // 16-bit indices (optional)
        VertexLayoutDesc    VertexLayout;
        uint32              VertexCount = 0;
        uint32              IndexCount = 0;
        bool                Use16BitIndices = false;
    };

    //=============================================================================
    // RHI Resource Handles - 不透明句柄，Level不需要知道内部实现
    //=============================================================================
    using RHIShaderHandle       = uint64;
    using RHIBufferHandle       = uint64;
    using RHITextureHandle      = uint64;
    using RHIPipelineHandle     = uint64;
    using RHIDescriptorHandle   = uint64;

    constexpr RHIShaderHandle       InvalidShaderHandle     = 0;
    constexpr RHIBufferHandle       InvalidBufferHandle     = 0;
    constexpr RHITextureHandle      InvalidTextureHandle    = 0;
    constexpr RHIPipelineHandle     InvalidPipelineHandle   = 0;
    constexpr RHIDescriptorHandle   InvalidDescriptorHandle = 0;

    //=============================================================================
    // Draw Command - Level提交的绘制命令
    //=============================================================================
    struct DrawCommand
    {
        RHIPipelineHandle   Pipeline = InvalidPipelineHandle;
        RHIBufferHandle     VertexBuffer = InvalidBufferHandle;
        RHIBufferHandle     IndexBuffer = InvalidBufferHandle;
        uint32              IndexCount = 0;
        uint32              InstanceCount = 1;
        uint32              StartIndex = 0;
        int32               BaseVertex = 0;
        uint32              StartInstance = 0;
        
        // Constant buffers
        std::vector<RHIBufferHandle> ConstantBuffers;
        
        // Textures
        std::vector<RHITextureHandle> Textures;
    };

} // namespace Framework
