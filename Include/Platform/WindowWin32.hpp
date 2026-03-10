//***************************************************************************************
// WindowWin32.hpp
// 
// Windows platform window implementation.
//***************************************************************************************

#pragma once

#include "Window.hpp"

#if defined(PLATFORM_WINDOWS)

namespace Framework
{
    //=============================================================================
    // WindowWin32 - Windows platform window implementation
    //=============================================================================
    class WindowWin32 : public IWindow
    {
    public:
        WindowWin32() = default;
        ~WindowWin32() override;

        //-------------------------------------------------------------------------
        // IWindow Implementation
        //-------------------------------------------------------------------------
        bool Create(const WindowConfig& config) override;
        void Destroy() override;
        bool IsValid() const override { return m_Hwnd != nullptr; }

        uint32 GetWidth() const override { return m_Width; }
        uint32 GetHeight() const override { return m_Height; }
        float GetAspectRatio() const override;
        std::wstring GetTitle() const override { return m_Title; }
        void SetTitle(const std::wstring& title) override;
        void SetSize(uint32 width, uint32 height) override;
        void SetPosition(int32 x, int32 y) override;

        bool IsFullscreen() const override { return m_IsFullscreen; }
        void SetFullscreen(bool fullscreen) override;
        bool IsWindowMinimized() const override { return m_IsMinimized; }
        bool IsWindowMaximized() const override { return m_IsMaximized; }
        bool IsFocused() const override { return m_IsFocused; }
        bool IsVisible() const override { return m_IsVisible; }
        void SetVisible(bool visible) override;

        NativeWindowHandle GetNativeHandle() const override;

        void ProcessEvents() override;
        bool ShouldClose() const override { return m_ShouldClose; }
        void RequestClose() override { m_ShouldClose = true; }

        void SetEventCallback(WindowEventCallback callback) override { m_EventCallback = std::move(callback); }
        void SetMouseCallback(MouseCallback callback) override { m_MouseCallback = std::move(callback); }
        void SetMouseMoveCallback(MouseMoveCallback callback) override { m_MouseMoveCallback = std::move(callback); }
        void SetMouseScrollCallback(MouseScrollCallback callback) override { m_MouseScrollCallback = std::move(callback); }
        void SetKeyCallback(KeyCallback callback) override { m_KeyCallback = std::move(callback); }

        const MouseState& GetMouseState() const override { return m_MouseState; }
        const KeyboardState& GetKeyboardState() const override { return m_KeyboardState; }

        UniquePtr<IWindow> CreateChildWindow(const WindowConfig& config) override;

        //-------------------------------------------------------------------------
        // Win32 Specific
        //-------------------------------------------------------------------------
        HWND GetHwnd() const { return m_Hwnd; }
        HINSTANCE GetHInstance() const { return m_HInstance; }

        // Window procedure
        LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    private:
        bool RegisterWindowClass();
        KeyCode TranslateKeyCode(WPARAM wParam) const;

    private:
        HWND         m_Hwnd = nullptr;
        HINSTANCE    m_HInstance = nullptr;
        std::wstring m_Title;
        std::wstring m_ClassName;
        
        uint32 m_Width = 0;
        uint32 m_Height = 0;
        
        bool m_IsFullscreen = false;
        bool m_IsMinimized = false;
        bool m_IsMaximized = false;
        bool m_IsFocused = false;
        bool m_IsVisible = false;
        bool m_IsResizing = false;
        bool m_ShouldClose = false;
        bool m_IsChildWindow = false;

        // Saved window state for fullscreen toggle
        RECT  m_SavedWindowRect = {};
        DWORD m_SavedWindowStyle = 0;

        // Input state
        MouseState    m_MouseState;
        KeyboardState m_KeyboardState;

        // Callbacks
        WindowEventCallback  m_EventCallback;
        MouseCallback        m_MouseCallback;
        MouseMoveCallback    m_MouseMoveCallback;
        MouseScrollCallback  m_MouseScrollCallback;
        KeyCallback          m_KeyCallback;

        // Static window counter for unique class names
        static uint32 s_WindowCount;
    };

} // namespace Framework

#endif // PLATFORM_WINDOWS
