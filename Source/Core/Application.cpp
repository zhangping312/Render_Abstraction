//***************************************************************************************
// Application.cpp
//***************************************************************************************

#include "Core/Application.hpp"
#include "Level/Level.hpp"
#include "Level/LevelManager.hpp"
#include "Platform/Window.hpp"
#include "RHI/Renderer.hpp"
#include "RHI/RHIDevice.hpp"
#include <iostream>

namespace Framework
{
    Application* Application::s_Instance = nullptr;

    Application::Application(HINSTANCE hInstance, const ApplicationConfig& config)
        : m_Config(config)
        , m_AppInst(hInstance)
    {
        FW_ASSERT(s_Instance == nullptr, "Only one Application instance allowed");
        s_Instance = this;

        // Set default API if not specified
        if (m_Config.RenderDevice.API == RenderAPI::None)
        {
            m_Config.RenderDevice.API = RenderAPI::DirectX12;
        }

        // Enable debug layer in debug builds
#if defined(DEBUG) || defined(_DEBUG)
        m_Config.RenderDevice.EnableDebugLayer = true;
#endif

        // Sync surface size with window size
        m_Config.Surface.Width = config.Width;
        m_Config.Surface.Height = config.Height;
    }

    Application::~Application()
    {
        // Shutdown renderer
        if (m_Renderer)
        {
            m_Renderer->Shutdown();
            delete m_Renderer;
            m_Renderer = nullptr;
        }

        // Destroy window
        if (m_MainWindow)
        {
            WindowManager::Instance().DestroyWindow(m_MainWindow);
            m_MainWindow = nullptr;
        }

        s_Instance = nullptr;
    }

    int Application::Run()
    {
        if (!Initialize())
        {
            return -1;
        }

        m_IsRunning = true;
        m_Timer.Reset();

        while (m_IsRunning)
        {
            // Process window events
            WindowManager::Instance().ProcessAllEvents();

            // Check if main window should close
            if (m_MainWindow && m_MainWindow->ShouldClose())
            {
                m_IsRunning = false;
                break;
            }

            m_Timer.Tick();

            if (!m_IsPaused)
            {
                CalculateFrameStats();
                
                // Process any pending level changes before update/render
                LevelManager::Instance().ProcessPendingLevelChange();
                
                Update(m_Timer);
                Render(m_Timer);
            }
            else
            {
                Sleep(100);
            }
        }

        return 0;
    }

    void Application::Pause()
    {
        if (!m_IsPaused)
        {
            m_IsPaused = true;
            m_Timer.Stop();
        }
    }

    void Application::Resume()
    {
        if (m_IsPaused)
        {
            m_IsPaused = false;
            m_Timer.Start();
        }
    }

    bool Application::Initialize()
    {
        if (!InitMainWindow())
            return false;

        if (!InitRenderer())
            return false;

        OnResize();
        return true;
    }

    bool Application::InitMainWindow()
    {
        WindowConfig windowConfig;
        windowConfig.Title = m_Config.Title;
        windowConfig.Width = m_Config.Width;
        windowConfig.Height = m_Config.Height;
        windowConfig.Fullscreen = !m_Config.Windowed;

        m_MainWindow = WindowManager::Instance().CreatePlatformWindow(windowConfig);
        if (!m_MainWindow)
        {
            return false;
        }

        SetupWindowCallbacks();
        return true;
    }

    bool Application::InitRenderer()
    {
        // Create renderer
        m_Renderer = new Renderer();

        // Setup renderer config
        RendererConfig rendererConfig;
        rendererConfig.PrimaryDevice = m_Config.RenderDevice;
        rendererConfig.DefaultSurface = m_Config.Surface;

        if (!m_Renderer->Initialize(rendererConfig))
        {
            delete m_Renderer;
            m_Renderer = nullptr;
            return false;
        }

        // Create main render target
        m_MainRenderTarget = m_Renderer->CreateRenderTarget(
            m_MainWindow,
            m_Config.Surface);

        if (!m_MainRenderTarget)
        {
            return false;
        }

        return true;
    }

    void Application::SetupWindowCallbacks()
    {
        if (!m_MainWindow)
            return;

        // Window event callback
        m_MainWindow->SetEventCallback([this](const WindowEvent& event)
        {
            switch (event.Type)
            {
            case WindowEventType::Resize:
                if (event.Data.Resize.Width > 0 && event.Data.Resize.Height > 0)
                {
                    if (!m_IsResizing)
                    {
                        OnResize();
                    }
                }
                break;

            case WindowEventType::Minimize:
                m_IsPaused = true;
                m_IsMinimized = true;
                m_IsMaximized = false;
                break;

            case WindowEventType::Maximize:
                m_IsPaused = false;
                m_IsMinimized = false;
                m_IsMaximized = true;
                OnResize();
                break;

            case WindowEventType::Restore:
                if (m_IsMinimized)
                {
                    m_IsPaused = false;
                    m_IsMinimized = false;
                    OnResize();
                }
                else if (m_IsMaximized)
                {
                    m_IsPaused = false;
                    m_IsMaximized = false;
                    OnResize();
                }
                break;

            case WindowEventType::Focus:
                Resume();
                break;

            case WindowEventType::LostFocus:
                Pause();
                break;

            default:
                break;
            }
        });

        // Mouse callbacks
        m_MainWindow->SetMouseCallback([this](MouseButton button, int32 x, int32 y, bool pressed)
        {
            int btn = static_cast<int>(button);
            if (pressed)
            {
                OnMouseDown(btn, x, y);
                Level* activeLevel = LevelManager::Instance().GetActiveLevel();
                if (activeLevel)
                    activeLevel->OnMouseDown(btn, x, y);
            }
            else
            {
                OnMouseUp(btn, x, y);
                Level* activeLevel = LevelManager::Instance().GetActiveLevel();
                if (activeLevel)
                    activeLevel->OnMouseUp(btn, x, y);
            }
        });

        m_MainWindow->SetMouseMoveCallback([this](int32 x, int32 y)
        {
            OnMouseMove(x, y);
            Level* activeLevel = LevelManager::Instance().GetActiveLevel();
            if (activeLevel)
                activeLevel->OnMouseMove(x, y);
        });

        // Key callback
        m_MainWindow->SetKeyCallback([this](KeyCode key, bool pressed)
        {
            Level* activeLevel = LevelManager::Instance().GetActiveLevel();

            if (!pressed)  // Key up
            {
                if (key == KeyCode::Escape)
                {
                    m_MainWindow->RequestClose();
                }
                else if (key == KeyCode::Left)
                {
                    LevelManager::Instance().RequestPrevLevel();
                }
                else if (key == KeyCode::Right)
                {
                    LevelManager::Instance().RequestNextLevel();
                }

                OnKeyUp(key);
                if (activeLevel)
                {
                    activeLevel->OnKeyUp(key);
                }
            }
            else  // Key down
            {
                OnKeyDown(key);
                if (activeLevel)
                {
                    activeLevel->OnKeyDown(key);
                }
            }
        });
    }

    void Application::OnResize()
    {
        if (!m_MainWindow || !m_MainRenderTarget || !m_Renderer)
            return;

        uint32 width = m_MainWindow->GetWidth();
        uint32 height = m_MainWindow->GetHeight();

        if (width == 0 || height == 0)
            return;

        // Resize render target
        m_Renderer->OnWindowResize(m_MainWindow, width, height);

        // Notify active level
        Level* activeLevel = LevelManager::Instance().GetActiveLevel();
        if (activeLevel)
        {
            activeLevel->OnResize(width, height);
        }
    }

    void Application::Update(const GameTimer& timer)
    {
        Level* activeLevel = LevelManager::Instance().GetActiveLevel();
        if (activeLevel)
        {
            try
            {
                activeLevel->Update(timer);
            }
            catch (std::exception& e)
            {
                std::cerr << "[Update] Exception: " << e.what() << std::endl;
                throw;
            }
        }
    }

    void Application::Render(const GameTimer& timer)
    {
        Level* activeLevel = LevelManager::Instance().GetActiveLevel();
        if (activeLevel)
        {
            try
            {
                activeLevel->Render(timer);
            }
            catch (std::exception& e)
            {
                std::cerr << "[Render] Exception: " << e.what() << std::endl;
                throw;
            }
        }
    }

    uint32 Application::GetClientWidth() const
    {
        return m_MainWindow ? m_MainWindow->GetWidth() : 0;
    }

    uint32 Application::GetClientHeight() const
    {
        return m_MainWindow ? m_MainWindow->GetHeight() : 0;
    }

    float Application::GetAspectRatio() const
    {
        return m_MainWindow ? m_MainWindow->GetAspectRatio() : 1.0f;
    }

    IRHIDevice* Application::GetPrimaryDevice() const
    {
        return m_Renderer ? m_Renderer->GetPrimaryDevice() : nullptr;
    }

    RenderAPI Application::GetCurrentAPI() const
    {
        auto* device = GetPrimaryDevice();
        return device ? device->GetAPI() : RenderAPI::None;
    }

    void Application::CalculateFrameStats()
    {
        static int frameCnt = 0;
        static float timeElapsed = 0.0f;

        frameCnt++;

        if ((m_Timer.TotalTime() - timeElapsed) >= 1.0f)
        {
            float fps = static_cast<float>(frameCnt);
            float mspf = 1000.0f / fps;

            std::wstring fpsStr = std::to_wstring(fps);
            std::wstring mspfStr = std::to_wstring(mspf);

            std::wstring windowText = m_Config.Title +
                L"    fps: " + fpsStr +
                L"   mspf: " + mspfStr;

            if (m_MainWindow)
            {
                m_MainWindow->SetTitle(windowText);
            }

            frameCnt = 0;
            timeElapsed += 1.0f;
        }
    }

    void Application::OnMouseDown(int button, int x, int y)
    {
        // Base implementation - can be overridden
    }

    void Application::OnMouseUp(int button, int x, int y)
    {
        // Base implementation - can be overridden
    }

    void Application::OnMouseMove(int x, int y)
    {
        // Base implementation - can be overridden
    }

    void Application::OnKeyDown(KeyCode key)
    {
        // Base implementation - can be overridden
    }

    void Application::OnKeyUp(KeyCode key)
    {
        // Base implementation - can be overridden
    }

} // namespace Framework
