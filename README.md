# Render Abstraction Framework

基于《Introduction to 3D Game Programming with DirectX 12》一书的统一学习框架，现已升级为支持多渲染API的抽象架构。

## 🎯 主要特性

### 多渲染API支持
- ✅ **DirectX 12** - 完整实现
- 🔧 **Vulkan** - 骨架实现（需要Vulkan SDK）
- 📋 **DirectX 11** - 预留接口（旧时代API支持）
- 📋 **OpenGL** - 预留接口（旧时代API支持）
- 📋 **Metal** - 预留接口（macOS支持）

### 多平台窗口系统
- ✅ **Windows** - 完整实现
- 📋 **macOS** - 预留接口
- 📋 **Linux** - 预留接口

### 高级渲染特性
- 🔧 多显卡支持（主显卡渲染 + 副显卡后处理/计算）
- 🔧 多线程渲染
- 🔧 多窗口/多视口支持
- 🔧 同一程序多API渲染对比

## 📁 项目结构

```
RenderAbstraction/
├── xmake.lua                   # xmake 构建配置
├── README.md                   # 本文件
├── Assets/                     # 资源文件
│   ├── Shaders/               # HLSL 着色器 (按章节组织)
│   ├── Textures/              # 纹理资源
│   └── Models/                # 模型文件
├── Include/
│   ├── Core/                  # 核心框架
│   │   ├── Prerequisites.hpp  # 公共包含和类型定义
│   │   ├── Exception.hpp      # 异常处理
│   │   ├── Application.hpp    # 主应用程序类
│   │   └── GameTimer.hpp      # 高精度计时器
│   ├── Platform/              # 平台抽象层 (新)
│   │   ├── PlatformTypes.hpp  # 平台无关类型定义
│   │   ├── Window.hpp         # 窗口接口
│   │   └── WindowWin32.hpp    # Windows窗口实现
│   ├── RHI/                   # 渲染硬件接口 (新)
│   │   ├── RHITypes.hpp       # RHI类型定义
│   │   ├── RHIDevice.hpp      # 设备接口
│   │   ├── Renderer.hpp       # 高级渲染器
│   │   ├── D3D12/             # DirectX 12 后端
│   │   │   └── D3D12Device.hpp
│   │   └── Vulkan/            # Vulkan 后端
│   │       └── VulkanDevice.hpp
│   ├── Graphics/              # 图形工具
│   ├── Math/                  # 数学工具
│   ├── Level/                 # 关卡系统
│   └── Levels/                # 具体关卡实现
├── Source/
│   ├── Core/
│   ├── Platform/              # 平台实现 (新)
│   ├── RHI/                   # RHI实现 (新)
│   │   ├── Renderer.cpp
│   │   ├── D3D12/
│   │   └── Vulkan/
│   ├── Graphics/
│   ├── Level/
│   ├── Levels/
│   └── Main.cpp
└── ThirdParty/
    └── imgui/                 # Dear ImGui (可选)
```

## 🏗️ 架构设计

### 渲染器配置示例

```cpp
// 单GPU DirectX 12 渲染
RendererConfig config;
config.PrimaryDevice.API = RenderAPI::DirectX12;
config.PrimaryDevice.GPUPref = GPUPreference::HighPerformance;

// 多GPU渲染配置
config.PrimaryDevice.MultiGPU = MultiGPUMode::UnlinkedMultiGPU;
config.PrimaryDevice.GPUAssignments = {
    { 0, GPUAssignment::Role::Primary },      // 主显卡：场景渲染
    { 1, GPUAssignment::Role::PostProcess },  // 副显卡：后处理
    { 2, GPUAssignment::Role::Compute }       // 第三张卡：计算
};

// 多线程渲染
config.PrimaryDevice.Threading.Mode = ThreadingMode::MultiThreaded;
config.PrimaryDevice.Threading.NumRenderThreads = 4;
config.PrimaryDevice.Threading.UseAsyncCompute = true;

// 多API对比模式
config.EnableMultiAPI = true;
config.AdditionalDevices.push_back({ .API = RenderAPI::Vulkan });
```

### 多窗口/多视口示例

```cpp
// 创建主窗口
IWindow* mainWindow = WindowManager::Instance().CreateWindow({
    .Title = L"Main Window",
    .Width = 1920,
    .Height = 1080
});

// 创建子窗口用于不同API渲染对比
WindowConfig childConfig;
childConfig.IsChildWindow = true;
childConfig.Width = 480;
childConfig.Height = 270;

// 左上: DirectX 12
auto* d3d12Viewport = mainWindow->CreateChildWindow(childConfig);
renderer.CreateRenderTarget(d3d12Viewport, surfaceConfig, d3d12Device);

// 右上: Vulkan
childConfig.PosX = 480;
auto* vulkanViewport = mainWindow->CreateChildWindow(childConfig);
renderer.CreateRenderTarget(vulkanViewport, surfaceConfig, vulkanDevice);
```

### RHI 抽象层

```cpp
// 设备无关的渲染代码
IRHIDevice* device = renderer.GetPrimaryDevice();
auto commandList = device->CreateCommandList(CommandQueueType::Graphics);

commandList->Reset();
commandList->SetViewport(viewport);
commandList->SetScissorRect(scissor);
commandList->ClearRenderTarget(rtv, { 0.1f, 0.1f, 0.1f, 1.0f });
commandList->ClearDepthStencil(dsv, { 1.0f, 0 });
// ... 渲染命令
commandList->Close();

device->GetGraphicsQueue()->ExecuteCommandLists(1, &commandList);
```

## 🔧 构建说明

### 前置条件

- Windows 10/11
- Visual Studio 2019 或更高版本
- [xmake](https://xmake.io/) 构建工具
- Windows SDK (包含 DirectX 12)
- Vulkan SDK (可选，用于Vulkan后端)

### 安装 xmake

```powershell
# 使用 winget
winget install xmake

# 或使用 scoop
scoop install xmake
```

### 安装 Vulkan SDK (可选)

1. 下载 [Vulkan SDK](https://vulkan.lunarg.com/sdk/home)
2. 安装并确保 `VULKAN_SDK` 环境变量已设置

### 构建步骤

```bash
# 查看构建配置信息
xmake info

# 配置项目
xmake f -m release

# 构建
xmake

# 运行
xmake run
```

### 常用命令

```bash
# Debug 构建
xmake f -m debug && xmake

# 生成 Visual Studio 解决方案
xmake vs

# 清理构建
xmake clean

# 完全清理
xmake clean-all
```

## 📚 章节对应的关卡 (27个示例)

| 章节 | 关卡类名 | 描述 | 状态 |
|------|---------|------|------|
| Ch04 | Level_Ch04_InitDirect3D | Direct3D 12 初始化 | ✅ 完整实现 |
| Ch06 | Level_Ch06_Box | 绘制彩色立方体 | ✅ 完整实现 |
| Ch07 | Level_Ch07_Shapes | 绘制多个几何体 | ⏳ 框架就绪 |
| Ch07 | Level_Ch07_LandAndWaves | 地形和波浪 | ⏳ 框架就绪 |
| ... | ... | ... | ... |

## 🎨 Level 系统

每个示例都实现为一个 `Level` 子类：

```cpp
class MyLevel : public Level
{
public:
    void OnLoad(Application* app) override
    {
        Level::OnLoad(app);
        
        // 获取RHI设备
        IRHIDevice* device = GetRHIDevice();
        
        // 检查当前使用的API
        if (IsUsingD3D12())
        {
            // D3D12 特定初始化
        }
        else if (IsUsingVulkan())
        {
            // Vulkan 特定初始化
        }
    }
    
    void Render(const GameTimer& timer) override
    {
        // 使用RHI抽象进行渲染
        auto* renderTarget = GetRenderTarget();
        // ...
    }

    LEVEL_CLASS_TYPE(MyLevel)
};
```

## 📝 代码风格

本项目遵循 [DiligentEngine](https://github.com/DiligentGraphics/DiligentEngine) 的代码风格：

- 类成员变量使用 `m_` 前缀
- 静态成员变量使用 `s_` 前缀
- 使用 `UniquePtr`, `SharedPtr`, `ComPtr` 智能指针别名
- 接口类使用 `I` 前缀（如 `IRHIDevice`）
- 宏使用 `FW_` 前缀

## 📄 许可证

本项目基于书籍示例代码，仅供学习使用。

## 🔗 参考资源

- [Introduction to 3D Game Programming with DirectX 12](http://www.d3dcoder.net/d3d12.htm)
- [DiligentEngine](https://github.com/DiligentGraphics/DiligentEngine)
- [Vulkan Tutorial](https://vulkan-tutorial.com/)
- [DirectX 12 Programming Guide](https://docs.microsoft.com/en-us/windows/win32/direct3d12/directx-12-programming-guide)
