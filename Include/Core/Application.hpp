//***************************************************************************************
// Application.hpp
// 
// Main application class that manages windows, rendering, and game loop.
// Completely decoupled from specific graphics APIs through RHI abstraction.
// 
// NOTE: This class has NO knowledge of underlying graphics APIs (D3D12, Vulkan, etc.)
// If you need native API access, use RendererNative through Level::GetRendererNative()
//***************************************************************************************

#pragma once

#include "Prerequisites.hpp"
#include "Exception.hpp"
#include "GameTimer.hpp"
#include "Platform/PlatformTypes.hpp"
#include "RHI/RHITypes.hpp"

namespace Framework
{
    // Forward declarations
    class Level;
    class IWindow;
    class Renderer;
    class IRHIDevice;
    struct RenderTarget;

    //=============================================================================
    // ApplicationConfig - Configuration for application initialization
    //=============================================================================
    struct ApplicationConfig
    {
        // Window settings
        std::wstring Title          = L"Framework Application";
        uint32       Width          = 1280;
        uint32       Height         = 720;
        bool         Windowed       = true;

        // Renderer settings
        RenderDeviceConfig RenderDevice;
        SurfaceConfig      Surface;

        // Convenience setters
        ApplicationConfig& SetTitle(const std::wstring& title) { Title = title; return *this; }
        ApplicationConfig& SetSize(uint32 w, uint32 h) { Width = w; Height = h; Surface.Width = w; Surface.Height = h; return *this; }
        ApplicationConfig& SetAPI(RenderAPI api) { RenderDevice.API = api; return *this; }
        ApplicationConfig& SetVSync(bool enable) { Surface.Present = enable ? PresentMode::VSync : PresentMode::Immediate; return *this; }
        ApplicationConfig& SetMSAA(uint32 sampleCount) { Surface.SampleCount = sampleCount; return *this; }
        ApplicationConfig& SetDebugLayer(bool enable) { RenderDevice.EnableDebugLayer = enable; return *this; }
    };

    //=============================================================================
    // Application - Main application class (API-agnostic)
    //=============================================================================
    class Application
    {
    public:
        Application(HINSTANCE hInstance, const ApplicationConfig& config = {});
        virtual ~Application();

        FW_NONCOPYABLE(Application)

        // Singleton access
        static Application* GetInstance() { return s_Instance; }

        // Main application entry point
        int Run();

        // Application control
        void Quit() { m_IsRunning = false; }
        void Pause();
        void Resume();

        //-------------------------------------------------------------------------
        // Window Accessors
        //-------------------------------------------------------------------------
        IWindow*  GetMainWindow() const { return m_MainWindow; }
        uint32    GetClientWidth() const;
        uint32    GetClientHeight() const;
        float     GetAspectRatio() const;

        //-------------------------------------------------------------------------
        // Renderer Accessors (API-agnostic)
        //-------------------------------------------------------------------------
        Renderer*     GetRenderer() const { return m_Renderer; }
        IRHIDevice*   GetPrimaryDevice() const;
        RenderTarget* GetMainRenderTarget() const { return m_MainRenderTarget; }
        RenderAPI     GetCurrentAPI() const;

        //-------------------------------------------------------------------------
        // Timer Access
        //-------------------------------------------------------------------------
        const GameTimer& GetTimer() const { return m_Timer; }

        //-------------------------------------------------------------------------
        // Configuration
        //-------------------------------------------------------------------------
        const ApplicationConfig& GetConfig() const { return m_Config; }

    protected:
        //-------------------------------------------------------------------------
        // Initialization
        //-------------------------------------------------------------------------
        bool Initialize();
        bool InitMainWindow();
        bool InitRenderer();
        
        virtual void OnResize();

        //-------------------------------------------------------------------------
        // Frame Methods
        //-------------------------------------------------------------------------
        virtual void Update(const GameTimer& timer);
        virtual void Render(const GameTimer& timer);

        //-------------------------------------------------------------------------
        // Input Handling
        //-------------------------------------------------------------------------
        virtual void OnMouseDown(int button, int x, int y);
        virtual void OnMouseUp(int button, int x, int y);
        virtual void OnMouseMove(int x, int y);
        virtual void OnKeyDown(KeyCode key);
        virtual void OnKeyUp(KeyCode key);

        //-------------------------------------------------------------------------
        // Utility
        //-------------------------------------------------------------------------
        void CalculateFrameStats();
        void SetupWindowCallbacks();

    protected:
        static Application* s_Instance;

        // Configuration
        ApplicationConfig m_Config;

        // Window (platform abstraction)
        IWindow* m_MainWindow = nullptr;

        // Renderer (RHI abstraction)
        Renderer* m_Renderer = nullptr;
        RenderTarget* m_MainRenderTarget = nullptr;

        // Application state
        bool m_IsRunning   = false;
        bool m_IsPaused    = false;
        bool m_IsMinimized = false;
        bool m_IsMaximized = false;
        bool m_IsResizing  = false;

        // Timer
        GameTimer m_Timer;

        // Legacy HINSTANCE for Windows (needed for some Win32 APIs)
        HINSTANCE m_AppInst = nullptr;
    };

} // namespace Framework
