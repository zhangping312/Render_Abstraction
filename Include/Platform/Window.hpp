//***************************************************************************************
// Window.hpp
// 
// Platform-agnostic window abstraction.
// Supports multiple windows, child windows, and cross-platform operation.
//***************************************************************************************

#pragma once

#include "PlatformTypes.hpp"
#include <functional>
#include <queue>

namespace Framework
{
    //=============================================================================
    // Window Event Callbacks
    //=============================================================================
    using WindowEventCallback = std::function<void(const WindowEvent&)>;
    using MouseCallback = std::function<void(MouseButton, int32 x, int32 y, bool pressed)>;
    using MouseMoveCallback = std::function<void(int32 x, int32 y)>;
    using MouseScrollCallback = std::function<void(int32 delta)>;
    using KeyCallback = std::function<void(KeyCode, bool pressed)>;

    //=============================================================================
    // IWindow - Window Interface
    //=============================================================================
    class IWindow
    {
    public:
        virtual ~IWindow() = default;

        //-------------------------------------------------------------------------
        // Lifecycle
        //-------------------------------------------------------------------------
        virtual bool Create(const WindowConfig& config) = 0;
        virtual void Destroy() = 0;
        virtual bool IsValid() const = 0;

        //-------------------------------------------------------------------------
        // Properties
        //-------------------------------------------------------------------------
        virtual uint32 GetWidth() const = 0;
        virtual uint32 GetHeight() const = 0;
        virtual float GetAspectRatio() const = 0;
        virtual std::wstring GetTitle() const = 0;
        virtual void SetTitle(const std::wstring& title) = 0;
        virtual void SetSize(uint32 width, uint32 height) = 0;
        virtual void SetPosition(int32 x, int32 y) = 0;
        
        virtual bool IsFullscreen() const = 0;
        virtual void SetFullscreen(bool fullscreen) = 0;
        virtual bool IsWindowMinimized() const = 0;
        virtual bool IsWindowMaximized() const = 0;
        virtual bool IsFocused() const = 0;
        virtual bool IsVisible() const = 0;
        virtual void SetVisible(bool visible) = 0;

        //-------------------------------------------------------------------------
        // Native Handle Access
        //-------------------------------------------------------------------------
        virtual NativeWindowHandle GetNativeHandle() const = 0;

        //-------------------------------------------------------------------------
        // Event Processing
        //-------------------------------------------------------------------------
        virtual void ProcessEvents() = 0;
        virtual bool ShouldClose() const = 0;
        virtual void RequestClose() = 0;

        //-------------------------------------------------------------------------
        // Event Callbacks
        //-------------------------------------------------------------------------
        virtual void SetEventCallback(WindowEventCallback callback) = 0;
        virtual void SetMouseCallback(MouseCallback callback) = 0;
        virtual void SetMouseMoveCallback(MouseMoveCallback callback) = 0;
        virtual void SetMouseScrollCallback(MouseScrollCallback callback) = 0;
        virtual void SetKeyCallback(KeyCallback callback) = 0;

        //-------------------------------------------------------------------------
        // Input State
        //-------------------------------------------------------------------------
        virtual const MouseState& GetMouseState() const = 0;
        virtual const KeyboardState& GetKeyboardState() const = 0;

        //-------------------------------------------------------------------------
        // Child Windows
        //-------------------------------------------------------------------------
        virtual UniquePtr<IWindow> CreateChildWindow(const WindowConfig& config) = 0;
    };

    //=============================================================================
    // WindowManager - Manages all windows in the application
    //=============================================================================
    class WindowManager
    {
    public:
        static WindowManager& Instance();

        // Create a new top-level window
        IWindow* CreatePlatformWindow(const WindowConfig& config);
        
        // Destroy a window
        void DestroyWindow(IWindow* window);
        
        // Get the main/primary window
        IWindow* GetMainWindow() const { return m_MainWindow; }
        
        // Get all windows
        const std::vector<UniquePtr<IWindow>>& GetWindows() const { return m_Windows; }
        
        // Process events for all windows
        void ProcessAllEvents();
        
        // Check if any window is still open
        bool HasOpenWindows() const;

    private:
        WindowManager() = default;
        ~WindowManager() = default;
        FW_NONCOPYABLE(WindowManager)

        std::vector<UniquePtr<IWindow>> m_Windows;
        IWindow* m_MainWindow = nullptr;
    };

    //=============================================================================
    // Platform-specific Window Factory
    //=============================================================================
    UniquePtr<IWindow> CreatePlatformWindow();

} // namespace Framework
