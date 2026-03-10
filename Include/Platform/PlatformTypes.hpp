//***************************************************************************************
// PlatformTypes.hpp
// 
// Platform-agnostic type definitions and forward declarations.
//***************************************************************************************

#pragma once

#include "Core/Prerequisites.hpp"

namespace Framework
{
    //=============================================================================
    // Platform Detection
    //=============================================================================
    enum class PlatformType
    {
        Windows,
        MacOS,
        Linux,
        Unknown
    };

#if defined(_WIN32) || defined(_WIN64)
    inline constexpr PlatformType CurrentPlatform = PlatformType::Windows;
#elif defined(__APPLE__)
    inline constexpr PlatformType CurrentPlatform = PlatformType::MacOS;
#elif defined(__linux__)
    inline constexpr PlatformType CurrentPlatform = PlatformType::Linux;
#else
    inline constexpr PlatformType CurrentPlatform = PlatformType::Unknown;
#endif

    //=============================================================================
    // Native Handle Types
    //=============================================================================
    struct NativeWindowHandle
    {
#if defined(PLATFORM_WINDOWS)
        HWND      hwnd = nullptr;
        HINSTANCE hinstance = nullptr;
#elif defined(__APPLE__)
        void* nsWindow = nullptr;  // NSWindow*
        void* nsView = nullptr;    // NSView* or CAMetalLayer*
#elif defined(__linux__)
        void* display = nullptr;   // Display* for X11
        unsigned long window = 0;  // Window for X11
#endif
    };

    //=============================================================================
    // Window Configuration
    //=============================================================================
    struct WindowConfig
    {
        std::wstring Title       = L"Framework Window";
        uint32       Width       = 1280;
        uint32       Height      = 720;
        int32        PosX        = -1;  // -1 = centered
        int32        PosY        = -1;  // -1 = centered
        bool         Resizable   = true;
        bool         Fullscreen  = false;
        bool         Borderless  = false;
        bool         Visible     = true;
        
        // Parent window for child windows (nullptr for top-level)
        NativeWindowHandle ParentWindow = {};
        
        // For sub-window/viewport support
        bool         IsChildWindow = false;
    };

    //=============================================================================
    // Window Events
    //=============================================================================
    enum class WindowEventType
    {
        None,
        Close,
        Resize,
        Move,
        Focus,
        LostFocus,
        Minimize,
        Maximize,
        Restore,
        MouseEnter,
        MouseLeave,
        DpiChange
    };

    struct WindowEvent
    {
        WindowEventType Type = WindowEventType::None;
        union
        {
            struct { uint32 Width; uint32 Height; } Resize;
            struct { int32 X; int32 Y; } Move;
            struct { float DpiScale; } DpiChange;
        } Data = {};
    };

    //=============================================================================
    // Input Events (Platform-agnostic)
    //=============================================================================
    enum class MouseButton
    {
        Left,
        Right,
        Middle,
        Button4,
        Button5
    };

    enum class KeyCode
    {
        Unknown = 0,
        
        // Letters
        A, B, C, D, E, F, G, H, I, J, K, L, M,
        N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
        
        // Numbers
        Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
        
        // Function keys
        F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
        
        // Special keys
        Escape, Tab, CapsLock, Shift, Control, Alt, Space,
        Enter, Backspace, Delete, Insert, Home, End, PageUp, PageDown,
        
        // Arrow keys
        Left, Right, Up, Down,
        
        // Numpad
        Numpad0, Numpad1, Numpad2, Numpad3, Numpad4,
        Numpad5, Numpad6, Numpad7, Numpad8, Numpad9,
        NumpadAdd, NumpadSubtract, NumpadMultiply, NumpadDivide, NumpadEnter,
        
        Count
    };

    struct MouseState
    {
        int32 X = 0;
        int32 Y = 0;
        int32 DeltaX = 0;
        int32 DeltaY = 0;
        int32 ScrollDelta = 0;
        bool  Buttons[5] = { false };
    };

    struct KeyboardState
    {
        bool Keys[static_cast<size_t>(KeyCode::Count)] = { false };
        
        bool IsKeyDown(KeyCode key) const { return Keys[static_cast<size_t>(key)]; }
    };

} // namespace Framework
