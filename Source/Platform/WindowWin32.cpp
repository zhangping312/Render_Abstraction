//***************************************************************************************
// WindowWin32.cpp
//***************************************************************************************

#include "Platform/WindowWin32.hpp"

#if defined(PLATFORM_WINDOWS)

namespace Framework
{
    uint32 WindowWin32::s_WindowCount = 0;

    namespace
    {
        // Map HWND to WindowWin32 instance for message routing
        std::unordered_map<HWND, WindowWin32*> s_WindowMap;

        LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
        {
            if (msg == WM_CREATE)
            {
                auto createStruct = reinterpret_cast<CREATESTRUCT*>(lParam);
                auto window = static_cast<WindowWin32*>(createStruct->lpCreateParams);
                s_WindowMap[hwnd] = window;
            }

            auto it = s_WindowMap.find(hwnd);
            if (it != s_WindowMap.end())
            {
                return it->second->HandleMessage(msg, wParam, lParam);
            }

            return DefWindowProc(hwnd, msg, wParam, lParam);
        }
    }

    WindowWin32::~WindowWin32()
    {
        Destroy();
    }

    bool WindowWin32::Create(const WindowConfig& config)
    {
        m_HInstance = GetModuleHandle(nullptr);
        m_Title = config.Title;
        m_Width = config.Width;
        m_Height = config.Height;
        m_IsChildWindow = config.IsChildWindow;

        if (!RegisterWindowClass())
        {
            return false;
        }

        // Calculate window style
        DWORD style = WS_OVERLAPPEDWINDOW;
        DWORD exStyle = WS_EX_APPWINDOW;

        if (config.IsChildWindow)
        {
            style = WS_CHILD | WS_VISIBLE;
            exStyle = 0;
        }
        else if (config.Borderless)
        {
            style = WS_POPUP;
        }
        else if (!config.Resizable)
        {
            style &= ~(WS_THICKFRAME | WS_MAXIMIZEBOX);
        }

        // Calculate window rectangle
        RECT rect = { 0, 0, static_cast<LONG>(config.Width), static_cast<LONG>(config.Height) };
        if (!config.IsChildWindow)
        {
            AdjustWindowRectEx(&rect, style, FALSE, exStyle);
        }

        int windowWidth = rect.right - rect.left;
        int windowHeight = rect.bottom - rect.top;

        // Calculate position
        int posX = config.PosX;
        int posY = config.PosY;

        if (posX < 0 || posY < 0)
        {
            // Center on screen
            int screenWidth = GetSystemMetrics(SM_CXSCREEN);
            int screenHeight = GetSystemMetrics(SM_CYSCREEN);
            posX = (screenWidth - windowWidth) / 2;
            posY = (screenHeight - windowHeight) / 2;
        }

        HWND parentHwnd = config.ParentWindow.hwnd;

        m_Hwnd = CreateWindowEx(
            exStyle,
            m_ClassName.c_str(),
            m_Title.c_str(),
            style,
            posX, posY,
            windowWidth, windowHeight,
            parentHwnd,
            nullptr,
            m_HInstance,
            this  // Pass this pointer for WM_CREATE
        );

        if (!m_Hwnd)
        {
            return false;
        }

        if (config.Visible)
        {
            ShowWindow(m_Hwnd, SW_SHOW);
            UpdateWindow(m_Hwnd);
            m_IsVisible = true;
        }

        if (config.Fullscreen)
        {
            SetFullscreen(true);
        }

        return true;
    }

    void WindowWin32::Destroy()
    {
        if (m_Hwnd)
        {
            s_WindowMap.erase(m_Hwnd);
            DestroyWindow(m_Hwnd);
            m_Hwnd = nullptr;
        }

        if (!m_ClassName.empty())
        {
            UnregisterClass(m_ClassName.c_str(), m_HInstance);
            m_ClassName.clear();
        }
    }

    bool WindowWin32::RegisterWindowClass()
    {
        // Generate unique class name
        m_ClassName = L"FrameworkWindow_" + std::to_wstring(s_WindowCount++);

        WNDCLASSEX wc = {};
        wc.cbSize        = sizeof(WNDCLASSEX);
        wc.style         = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
        wc.lpfnWndProc   = WindowProc;
        wc.cbClsExtra    = 0;
        wc.cbWndExtra    = 0;
        wc.hInstance     = m_HInstance;
        wc.hIcon         = LoadIcon(nullptr, IDI_APPLICATION);
        wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
        wc.lpszMenuName  = nullptr;
        wc.lpszClassName = m_ClassName.c_str();
        wc.hIconSm       = LoadIcon(nullptr, IDI_APPLICATION);

        return RegisterClassEx(&wc) != 0;
    }

    float WindowWin32::GetAspectRatio() const
    {
        return m_Height > 0 ? static_cast<float>(m_Width) / static_cast<float>(m_Height) : 1.0f;
    }

    void WindowWin32::SetTitle(const std::wstring& title)
    {
        m_Title = title;
        if (m_Hwnd)
        {
            SetWindowText(m_Hwnd, title.c_str());
        }
    }

    void WindowWin32::SetSize(uint32 width, uint32 height)
    {
        if (m_Hwnd && !m_IsFullscreen)
        {
            RECT rect = { 0, 0, static_cast<LONG>(width), static_cast<LONG>(height) };
            DWORD style = GetWindowLong(m_Hwnd, GWL_STYLE);
            DWORD exStyle = GetWindowLong(m_Hwnd, GWL_EXSTYLE);
            AdjustWindowRectEx(&rect, style, FALSE, exStyle);

            SetWindowPos(m_Hwnd, nullptr, 0, 0,
                rect.right - rect.left, rect.bottom - rect.top,
                SWP_NOMOVE | SWP_NOZORDER);
        }
    }

    void WindowWin32::SetPosition(int32 x, int32 y)
    {
        if (m_Hwnd && !m_IsFullscreen)
        {
            SetWindowPos(m_Hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        }
    }

    void WindowWin32::SetFullscreen(bool fullscreen)
    {
        if (m_IsFullscreen == fullscreen || !m_Hwnd)
            return;

        if (fullscreen)
        {
            // Save current window state
            GetWindowRect(m_Hwnd, &m_SavedWindowRect);
            m_SavedWindowStyle = GetWindowLong(m_Hwnd, GWL_STYLE);

            // Set borderless fullscreen
            SetWindowLong(m_Hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);

            HMONITOR monitor = MonitorFromWindow(m_Hwnd, MONITOR_DEFAULTTONEAREST);
            MONITORINFO monitorInfo = { sizeof(MONITORINFO) };
            GetMonitorInfo(monitor, &monitorInfo);

            SetWindowPos(m_Hwnd, HWND_TOP,
                monitorInfo.rcMonitor.left, monitorInfo.rcMonitor.top,
                monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
                monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top,
                SWP_FRAMECHANGED);
        }
        else
        {
            // Restore window state
            SetWindowLong(m_Hwnd, GWL_STYLE, m_SavedWindowStyle);
            SetWindowPos(m_Hwnd, nullptr,
                m_SavedWindowRect.left, m_SavedWindowRect.top,
                m_SavedWindowRect.right - m_SavedWindowRect.left,
                m_SavedWindowRect.bottom - m_SavedWindowRect.top,
                SWP_FRAMECHANGED | SWP_NOZORDER);
        }

        m_IsFullscreen = fullscreen;
    }

    void WindowWin32::SetVisible(bool visible)
    {
        if (m_Hwnd)
        {
            ShowWindow(m_Hwnd, visible ? SW_SHOW : SW_HIDE);
            m_IsVisible = visible;
        }
    }

    NativeWindowHandle WindowWin32::GetNativeHandle() const
    {
        NativeWindowHandle handle;
        handle.hwnd = m_Hwnd;
        handle.hinstance = m_HInstance;
        return handle;
    }

    void WindowWin32::ProcessEvents()
    {
        MSG msg;
        while (PeekMessage(&msg, m_Hwnd, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    UniquePtr<IWindow> WindowWin32::CreateChildWindow(const WindowConfig& config)
    {
        WindowConfig childConfig = config;
        childConfig.IsChildWindow = true;
        childConfig.ParentWindow = GetNativeHandle();

        auto childWindow = MakeUnique<WindowWin32>();
        if (childWindow->Create(childConfig))
        {
            return childWindow;
        }
        return nullptr;
    }

    KeyCode WindowWin32::TranslateKeyCode(WPARAM wParam) const
    {
        switch (wParam)
        {
            case 'A': return KeyCode::A;
            case 'B': return KeyCode::B;
            case 'C': return KeyCode::C;
            case 'D': return KeyCode::D;
            case 'E': return KeyCode::E;
            case 'F': return KeyCode::F;
            case 'G': return KeyCode::G;
            case 'H': return KeyCode::H;
            case 'I': return KeyCode::I;
            case 'J': return KeyCode::J;
            case 'K': return KeyCode::K;
            case 'L': return KeyCode::L;
            case 'M': return KeyCode::M;
            case 'N': return KeyCode::N;
            case 'O': return KeyCode::O;
            case 'P': return KeyCode::P;
            case 'Q': return KeyCode::Q;
            case 'R': return KeyCode::R;
            case 'S': return KeyCode::S;
            case 'T': return KeyCode::T;
            case 'U': return KeyCode::U;
            case 'V': return KeyCode::V;
            case 'W': return KeyCode::W;
            case 'X': return KeyCode::X;
            case 'Y': return KeyCode::Y;
            case 'Z': return KeyCode::Z;
            case '0': return KeyCode::Num0;
            case '1': return KeyCode::Num1;
            case '2': return KeyCode::Num2;
            case '3': return KeyCode::Num3;
            case '4': return KeyCode::Num4;
            case '5': return KeyCode::Num5;
            case '6': return KeyCode::Num6;
            case '7': return KeyCode::Num7;
            case '8': return KeyCode::Num8;
            case '9': return KeyCode::Num9;
            case VK_F1: return KeyCode::F1;
            case VK_F2: return KeyCode::F2;
            case VK_F3: return KeyCode::F3;
            case VK_F4: return KeyCode::F4;
            case VK_F5: return KeyCode::F5;
            case VK_F6: return KeyCode::F6;
            case VK_F7: return KeyCode::F7;
            case VK_F8: return KeyCode::F8;
            case VK_F9: return KeyCode::F9;
            case VK_F10: return KeyCode::F10;
            case VK_F11: return KeyCode::F11;
            case VK_F12: return KeyCode::F12;
            case VK_ESCAPE: return KeyCode::Escape;
            case VK_TAB: return KeyCode::Tab;
            case VK_CAPITAL: return KeyCode::CapsLock;
            case VK_SHIFT: return KeyCode::Shift;
            case VK_CONTROL: return KeyCode::Control;
            case VK_MENU: return KeyCode::Alt;
            case VK_SPACE: return KeyCode::Space;
            case VK_RETURN: return KeyCode::Enter;
            case VK_BACK: return KeyCode::Backspace;
            case VK_DELETE: return KeyCode::Delete;
            case VK_INSERT: return KeyCode::Insert;
            case VK_HOME: return KeyCode::Home;
            case VK_END: return KeyCode::End;
            case VK_PRIOR: return KeyCode::PageUp;
            case VK_NEXT: return KeyCode::PageDown;
            case VK_LEFT: return KeyCode::Left;
            case VK_RIGHT: return KeyCode::Right;
            case VK_UP: return KeyCode::Up;
            case VK_DOWN: return KeyCode::Down;
            default: return KeyCode::Unknown;
        }
    }

    LRESULT WindowWin32::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
    {
        switch (msg)
        {
        case WM_CLOSE:
            m_ShouldClose = true;
            if (m_EventCallback)
            {
                WindowEvent event;
                event.Type = WindowEventType::Close;
                m_EventCallback(event);
            }
            return 0;

        case WM_DESTROY:
            return 0;

        case WM_SIZE:
        {
            m_Width = LOWORD(lParam);
            m_Height = HIWORD(lParam);

            if (wParam == SIZE_MINIMIZED)
            {
                m_IsMinimized = true;
                m_IsMaximized = false;
                if (m_EventCallback)
                {
                    WindowEvent event;
                    event.Type = WindowEventType::Minimize;
                    m_EventCallback(event);
                }
            }
            else if (wParam == SIZE_MAXIMIZED)
            {
                m_IsMinimized = false;
                m_IsMaximized = true;
                if (m_EventCallback)
                {
                    WindowEvent event;
                    event.Type = WindowEventType::Maximize;
                    m_EventCallback(event);
                }
            }
            else if (wParam == SIZE_RESTORED)
            {
                if (m_IsMinimized || m_IsMaximized)
                {
                    m_IsMinimized = false;
                    m_IsMaximized = false;
                    if (m_EventCallback)
                    {
                        WindowEvent event;
                        event.Type = WindowEventType::Restore;
                        m_EventCallback(event);
                    }
                }
            }

            if (!m_IsResizing && m_EventCallback)
            {
                WindowEvent event;
                event.Type = WindowEventType::Resize;
                event.Data.Resize.Width = m_Width;
                event.Data.Resize.Height = m_Height;
                m_EventCallback(event);
            }
            return 0;
        }

        case WM_ENTERSIZEMOVE:
            m_IsResizing = true;
            return 0;

        case WM_EXITSIZEMOVE:
            m_IsResizing = false;
            if (m_EventCallback)
            {
                WindowEvent event;
                event.Type = WindowEventType::Resize;
                event.Data.Resize.Width = m_Width;
                event.Data.Resize.Height = m_Height;
                m_EventCallback(event);
            }
            return 0;

        case WM_SETFOCUS:
            m_IsFocused = true;
            if (m_EventCallback)
            {
                WindowEvent event;
                event.Type = WindowEventType::Focus;
                m_EventCallback(event);
            }
            return 0;

        case WM_KILLFOCUS:
            m_IsFocused = false;
            if (m_EventCallback)
            {
                WindowEvent event;
                event.Type = WindowEventType::LostFocus;
                m_EventCallback(event);
            }
            return 0;

        case WM_MOVE:
            if (m_EventCallback)
            {
                WindowEvent event;
                event.Type = WindowEventType::Move;
                event.Data.Move.X = static_cast<int16>(LOWORD(lParam));
                event.Data.Move.Y = static_cast<int16>(HIWORD(lParam));
                m_EventCallback(event);
            }
            return 0;

        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
        {
            SetCapture(m_Hwnd);
            MouseButton button = MouseButton::Left;
            if (msg == WM_RBUTTONDOWN) button = MouseButton::Right;
            else if (msg == WM_MBUTTONDOWN) button = MouseButton::Middle;

            m_MouseState.Buttons[static_cast<int>(button)] = true;

            if (m_MouseCallback)
            {
                m_MouseCallback(button, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), true);
            }
            return 0;
        }

        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
        {
            ReleaseCapture();
            MouseButton button = MouseButton::Left;
            if (msg == WM_RBUTTONUP) button = MouseButton::Right;
            else if (msg == WM_MBUTTONUP) button = MouseButton::Middle;

            m_MouseState.Buttons[static_cast<int>(button)] = false;

            if (m_MouseCallback)
            {
                m_MouseCallback(button, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), false);
            }
            return 0;
        }

        case WM_MOUSEMOVE:
        {
            int32 newX = GET_X_LPARAM(lParam);
            int32 newY = GET_Y_LPARAM(lParam);
            m_MouseState.DeltaX = newX - m_MouseState.X;
            m_MouseState.DeltaY = newY - m_MouseState.Y;
            m_MouseState.X = newX;
            m_MouseState.Y = newY;

            if (m_MouseMoveCallback)
            {
                m_MouseMoveCallback(newX, newY);
            }
            return 0;
        }

        case WM_MOUSEWHEEL:
        {
            int32 delta = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
            m_MouseState.ScrollDelta = delta;

            if (m_MouseScrollCallback)
            {
                m_MouseScrollCallback(delta);
            }
            return 0;
        }

        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
        {
            KeyCode key = TranslateKeyCode(wParam);
            if (key != KeyCode::Unknown)
            {
                m_KeyboardState.Keys[static_cast<size_t>(key)] = true;
                if (m_KeyCallback)
                {
                    m_KeyCallback(key, true);
                }
            }
            return 0;
        }

        case WM_KEYUP:
        case WM_SYSKEYUP:
        {
            KeyCode key = TranslateKeyCode(wParam);
            if (key != KeyCode::Unknown)
            {
                m_KeyboardState.Keys[static_cast<size_t>(key)] = false;
                if (m_KeyCallback)
                {
                    m_KeyCallback(key, false);
                }
            }
            return 0;
        }

        case WM_GETMINMAXINFO:
            reinterpret_cast<MINMAXINFO*>(lParam)->ptMinTrackSize.x = 200;
            reinterpret_cast<MINMAXINFO*>(lParam)->ptMinTrackSize.y = 200;
            return 0;

        case WM_MENUCHAR:
            // Don't beep when we alt-enter
            return MAKELRESULT(0, MNC_CLOSE);
        }

        return DefWindowProc(m_Hwnd, msg, wParam, lParam);
    }

    //=============================================================================
    // WindowManager Implementation
    //=============================================================================
    WindowManager& WindowManager::Instance()
    {
        static WindowManager instance;
        return instance;
    }

    IWindow* WindowManager::CreatePlatformWindow(const WindowConfig& config)
    {
        auto window = MakeUnique<WindowWin32>();
        if (!window->Create(config))
        {
            return nullptr;
        }

        IWindow* rawPtr = window.get();
        
        if (m_Windows.empty())
        {
            m_MainWindow = rawPtr;
        }

        m_Windows.push_back(std::move(window));
        return rawPtr;
    }

    void WindowManager::DestroyWindow(IWindow* window)
    {
        auto it = std::find_if(m_Windows.begin(), m_Windows.end(),
            [window](const UniquePtr<IWindow>& w) { return w.get() == window; });

        if (it != m_Windows.end())
        {
            if (m_MainWindow == window)
            {
                m_MainWindow = nullptr;
            }
            m_Windows.erase(it);
        }
    }

    void WindowManager::ProcessAllEvents()
    {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    bool WindowManager::HasOpenWindows() const
    {
        for (const auto& window : m_Windows)
        {
            if (!window->ShouldClose())
            {
                return true;
            }
        }
        return false;
    }

    //=============================================================================
    // Platform Factory
    //=============================================================================
    UniquePtr<IWindow> CreatePlatformWindow()
    {
        return MakeUnique<WindowWin32>();
    }

} // namespace Framework

#endif // PLATFORM_WINDOWS
