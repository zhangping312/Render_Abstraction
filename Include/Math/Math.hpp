//***************************************************************************************
// Math.hpp
// 
// Platform-agnostic math library for the Render Abstraction Framework.
// Provides Vector, Matrix, and Quaternion types that work across all platforms.
// 
// Design goals:
// - No platform-specific dependencies (no DirectXMath, no GLM required)
// - Simple, readable implementation
// - SIMD optimization can be added later via platform-specific backends
// - Compatible with shader constant buffer layouts (column-major matrices)
//***************************************************************************************

#pragma once

#include "Core/Prerequisites.hpp"
#include <cmath>
#include <algorithm>

namespace Framework
{
    //=============================================================================
    // Forward Declarations
    //=============================================================================
    struct Vector2;
    struct Vector3;
    struct Vector4;
    struct Matrix4x4;
    struct Quaternion;

    //=============================================================================
    // Math Constants
    //=============================================================================
    namespace Math
    {
        constexpr float Pi          = 3.14159265358979323846f;
        constexpr float TwoPi       = Pi * 2.0f;
        constexpr float HalfPi      = Pi * 0.5f;
        constexpr float QuarterPi   = Pi * 0.25f;
        constexpr float InvPi       = 1.0f / Pi;
        constexpr float Epsilon     = 1e-6f;
        constexpr float Deg2Rad     = Pi / 180.0f;
        constexpr float Rad2Deg     = 180.0f / Pi;

        inline float ToRadians(float degrees) { return degrees * Deg2Rad; }
        inline float ToDegrees(float radians) { return radians * Rad2Deg; }

        template<typename T>
        inline T Clamp(T value, T min, T max)
        {
            return value < min ? min : (value > max ? max : value);
        }

        template<typename T>
        inline T Lerp(T a, T b, float t)
        {
            return a + (b - a) * t;
        }

        inline float Sqrt(float x) { return std::sqrt(x); }
        inline float InvSqrt(float x) { return 1.0f / std::sqrt(x); }
        inline float Sin(float x) { return std::sin(x); }
        inline float Cos(float x) { return std::cos(x); }
        inline float Tan(float x) { return std::tan(x); }
        inline float Asin(float x) { return std::asin(x); }
        inline float Acos(float x) { return std::acos(x); }
        inline float Atan(float x) { return std::atan(x); }
        inline float Atan2(float y, float x) { return std::atan2(y, x); }
        inline float Abs(float x) { return std::abs(x); }
        inline float Floor(float x) { return std::floor(x); }
        inline float Ceil(float x) { return std::ceil(x); }
        inline float Round(float x) { return std::round(x); }
        inline float Fmod(float x, float y) { return std::fmod(x, y); }
        inline float Pow(float x, float y) { return std::pow(x, y); }
        inline float Min(float a, float b) { return a < b ? a : b; }
        inline float Max(float a, float b) { return a > b ? a : b; }
    }

    //=============================================================================
    // Vector2
    //=============================================================================
    struct Vector2
    {
        float x, y;

        Vector2() : x(0), y(0) {}
        Vector2(float x, float y) : x(x), y(y) {}
        explicit Vector2(float s) : x(s), y(s) {}

        // Operators
        Vector2 operator+(const Vector2& v) const { return Vector2(x + v.x, y + v.y); }
        Vector2 operator-(const Vector2& v) const { return Vector2(x - v.x, y - v.y); }
        Vector2 operator*(float s) const { return Vector2(x * s, y * s); }
        Vector2 operator/(float s) const { float inv = 1.0f / s; return Vector2(x * inv, y * inv); }
        Vector2 operator-() const { return Vector2(-x, -y); }

        Vector2& operator+=(const Vector2& v) { x += v.x; y += v.y; return *this; }
        Vector2& operator-=(const Vector2& v) { x -= v.x; y -= v.y; return *this; }
        Vector2& operator*=(float s) { x *= s; y *= s; return *this; }
        Vector2& operator/=(float s) { float inv = 1.0f / s; x *= inv; y *= inv; return *this; }

        bool operator==(const Vector2& v) const { return x == v.x && y == v.y; }
        bool operator!=(const Vector2& v) const { return !(*this == v); }

        float& operator[](int i) { return (&x)[i]; }
        float operator[](int i) const { return (&x)[i]; }

        // Methods
        float Length() const { return Math::Sqrt(x * x + y * y); }
        float LengthSquared() const { return x * x + y * y; }
        Vector2 Normalized() const { float len = Length(); return len > 0 ? *this / len : Vector2(); }
        void Normalize() { *this = Normalized(); }

        static float Dot(const Vector2& a, const Vector2& b) { return a.x * b.x + a.y * b.y; }
        static Vector2 Lerp(const Vector2& a, const Vector2& b, float t) { return a + (b - a) * t; }

        static const Vector2 Zero;
        static const Vector2 One;
        static const Vector2 UnitX;
        static const Vector2 UnitY;
    };

    inline Vector2 operator*(float s, const Vector2& v) { return v * s; }

    //=============================================================================
    // Vector3
    //=============================================================================
    struct Vector3
    {
        float x, y, z;

        Vector3() : x(0), y(0), z(0) {}
        Vector3(float x, float y, float z) : x(x), y(y), z(z) {}
        explicit Vector3(float s) : x(s), y(s), z(s) {}
        Vector3(const Vector2& v, float z = 0) : x(v.x), y(v.y), z(z) {}

        // Operators
        Vector3 operator+(const Vector3& v) const { return Vector3(x + v.x, y + v.y, z + v.z); }
        Vector3 operator-(const Vector3& v) const { return Vector3(x - v.x, y - v.y, z - v.z); }
        Vector3 operator*(float s) const { return Vector3(x * s, y * s, z * s); }
        Vector3 operator*(const Vector3& v) const { return Vector3(x * v.x, y * v.y, z * v.z); }
        Vector3 operator/(float s) const { float inv = 1.0f / s; return Vector3(x * inv, y * inv, z * inv); }
        Vector3 operator-() const { return Vector3(-x, -y, -z); }

        Vector3& operator+=(const Vector3& v) { x += v.x; y += v.y; z += v.z; return *this; }
        Vector3& operator-=(const Vector3& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
        Vector3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
        Vector3& operator/=(float s) { float inv = 1.0f / s; x *= inv; y *= inv; z *= inv; return *this; }

        bool operator==(const Vector3& v) const { return x == v.x && y == v.y && z == v.z; }
        bool operator!=(const Vector3& v) const { return !(*this == v); }

        float& operator[](int i) { return (&x)[i]; }
        float operator[](int i) const { return (&x)[i]; }

        // Methods
        float Length() const { return Math::Sqrt(x * x + y * y + z * z); }
        float LengthSquared() const { return x * x + y * y + z * z; }
        Vector3 Normalized() const { float len = Length(); return len > 0 ? *this / len : Vector3(); }
        void Normalize() { *this = Normalized(); }

        static float Dot(const Vector3& a, const Vector3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
        static Vector3 Cross(const Vector3& a, const Vector3& b)
        {
            return Vector3(
                a.y * b.z - a.z * b.y,
                a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x
            );
        }
        static Vector3 Lerp(const Vector3& a, const Vector3& b, float t) { return a + (b - a) * t; }
        static Vector3 Reflect(const Vector3& v, const Vector3& n) { return v - n * (2.0f * Dot(v, n)); }

        static const Vector3 Zero;
        static const Vector3 One;
        static const Vector3 UnitX;
        static const Vector3 UnitY;
        static const Vector3 UnitZ;
        static const Vector3 Up;
        static const Vector3 Down;
        static const Vector3 Forward;
        static const Vector3 Back;
        static const Vector3 Left;
        static const Vector3 Right;
    };

    inline Vector3 operator*(float s, const Vector3& v) { return v * s; }

    //=============================================================================
    // Vector4
    //=============================================================================
    struct Vector4
    {
        float x, y, z, w;

        Vector4() : x(0), y(0), z(0), w(0) {}
        Vector4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
        explicit Vector4(float s) : x(s), y(s), z(s), w(s) {}
        Vector4(const Vector3& v, float w = 0) : x(v.x), y(v.y), z(v.z), w(w) {}
        Vector4(const Vector2& v, float z = 0, float w = 0) : x(v.x), y(v.y), z(z), w(w) {}

        // Operators
        Vector4 operator+(const Vector4& v) const { return Vector4(x + v.x, y + v.y, z + v.z, w + v.w); }
        Vector4 operator-(const Vector4& v) const { return Vector4(x - v.x, y - v.y, z - v.z, w - v.w); }
        Vector4 operator*(float s) const { return Vector4(x * s, y * s, z * s, w * s); }
        Vector4 operator/(float s) const { float inv = 1.0f / s; return Vector4(x * inv, y * inv, z * inv, w * inv); }
        Vector4 operator-() const { return Vector4(-x, -y, -z, -w); }

        Vector4& operator+=(const Vector4& v) { x += v.x; y += v.y; z += v.z; w += v.w; return *this; }
        Vector4& operator-=(const Vector4& v) { x -= v.x; y -= v.y; z -= v.z; w -= v.w; return *this; }
        Vector4& operator*=(float s) { x *= s; y *= s; z *= s; w *= s; return *this; }
        Vector4& operator/=(float s) { float inv = 1.0f / s; x *= inv; y *= inv; z *= inv; w *= inv; return *this; }

        bool operator==(const Vector4& v) const { return x == v.x && y == v.y && z == v.z && w == v.w; }
        bool operator!=(const Vector4& v) const { return !(*this == v); }

        float& operator[](int i) { return (&x)[i]; }
        float operator[](int i) const { return (&x)[i]; }

        // Methods
        float Length() const { return Math::Sqrt(x * x + y * y + z * z + w * w); }
        float LengthSquared() const { return x * x + y * y + z * z + w * w; }
        Vector4 Normalized() const { float len = Length(); return len > 0 ? *this / len : Vector4(); }
        void Normalize() { *this = Normalized(); }

        Vector3 XYZ() const { return Vector3(x, y, z); }
        Vector2 XY() const { return Vector2(x, y); }

        static float Dot(const Vector4& a, const Vector4& b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
        static Vector4 Lerp(const Vector4& a, const Vector4& b, float t) { return a + (b - a) * t; }

        static const Vector4 Zero;
        static const Vector4 One;
        static const Vector4 UnitX;
        static const Vector4 UnitY;
        static const Vector4 UnitZ;
        static const Vector4 UnitW;
    };

    inline Vector4 operator*(float s, const Vector4& v) { return v * s; }

    //=============================================================================
    // Matrix4x4
    // Row-major storage, but column-major semantics for shader compatibility.
    // m[row][col] access pattern.
    //=============================================================================
    struct Matrix4x4
    {
        float m[4][4];

        Matrix4x4()
        {
            m[0][0] = 1; m[0][1] = 0; m[0][2] = 0; m[0][3] = 0;
            m[1][0] = 0; m[1][1] = 1; m[1][2] = 0; m[1][3] = 0;
            m[2][0] = 0; m[2][1] = 0; m[2][2] = 1; m[2][3] = 0;
            m[3][0] = 0; m[3][1] = 0; m[3][2] = 0; m[3][3] = 1;
        }

        Matrix4x4(
            float m00, float m01, float m02, float m03,
            float m10, float m11, float m12, float m13,
            float m20, float m21, float m22, float m23,
            float m30, float m31, float m32, float m33)
        {
            m[0][0] = m00; m[0][1] = m01; m[0][2] = m02; m[0][3] = m03;
            m[1][0] = m10; m[1][1] = m11; m[1][2] = m12; m[1][3] = m13;
            m[2][0] = m20; m[2][1] = m21; m[2][2] = m22; m[2][3] = m23;
            m[3][0] = m30; m[3][1] = m31; m[3][2] = m32; m[3][3] = m33;
        }

        // Row access
        float* operator[](int row) { return m[row]; }
        const float* operator[](int row) const { return m[row]; }

        // Matrix multiplication
        Matrix4x4 operator*(const Matrix4x4& other) const
        {
            Matrix4x4 result;
            for (int i = 0; i < 4; ++i)
            {
                for (int j = 0; j < 4; ++j)
                {
                    result.m[i][j] = 
                        m[i][0] * other.m[0][j] +
                        m[i][1] * other.m[1][j] +
                        m[i][2] * other.m[2][j] +
                        m[i][3] * other.m[3][j];
                }
            }
            return result;
        }

        Matrix4x4& operator*=(const Matrix4x4& other)
        {
            *this = *this * other;
            return *this;
        }

        // Transform a point (w=1)
        Vector3 TransformPoint(const Vector3& p) const
        {
            float w = m[3][0] * p.x + m[3][1] * p.y + m[3][2] * p.z + m[3][3];
            float invW = 1.0f / w;
            return Vector3(
                (m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z + m[0][3]) * invW,
                (m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z + m[1][3]) * invW,
                (m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z + m[2][3]) * invW
            );
        }

        // Transform a direction (w=0)
        Vector3 TransformVector(const Vector3& v) const
        {
            return Vector3(
                m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z,
                m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
                m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z
            );
        }

        // Transform Vector4
        Vector4 Transform(const Vector4& v) const
        {
            return Vector4(
                m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3] * v.w,
                m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3] * v.w,
                m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] * v.w,
                m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3] * v.w
            );
        }

        // Transpose
        Matrix4x4 Transposed() const
        {
            return Matrix4x4(
                m[0][0], m[1][0], m[2][0], m[3][0],
                m[0][1], m[1][1], m[2][1], m[3][1],
                m[0][2], m[1][2], m[2][2], m[3][2],
                m[0][3], m[1][3], m[2][3], m[3][3]
            );
        }

        // Determinant
        float Determinant() const;

        // Inverse
        Matrix4x4 Inverse() const;

        // Get translation component
        Vector3 GetTranslation() const { return Vector3(m[0][3], m[1][3], m[2][3]); }

        // Get scale (assumes no shear)
        Vector3 GetScale() const
        {
            return Vector3(
                Vector3(m[0][0], m[1][0], m[2][0]).Length(),
                Vector3(m[0][1], m[1][1], m[2][1]).Length(),
                Vector3(m[0][2], m[1][2], m[2][2]).Length()
            );
        }

        // Static factory methods
        static Matrix4x4 Identity();
        static Matrix4x4 Translation(float x, float y, float z);
        static Matrix4x4 Translation(const Vector3& t);
        static Matrix4x4 Scaling(float x, float y, float z);
        static Matrix4x4 Scaling(const Vector3& s);
        static Matrix4x4 Scaling(float s);
        static Matrix4x4 RotationX(float radians);
        static Matrix4x4 RotationY(float radians);
        static Matrix4x4 RotationZ(float radians);
        static Matrix4x4 RotationAxis(const Vector3& axis, float radians);

        // View/Projection matrices (Left-handed coordinate system)
        static Matrix4x4 LookAtLH(const Vector3& eye, const Vector3& target, const Vector3& up);
        static Matrix4x4 PerspectiveFovLH(float fovY, float aspect, float nearZ, float farZ);
        static Matrix4x4 OrthographicLH(float width, float height, float nearZ, float farZ);
    };

    //=============================================================================
    // Quaternion
    //=============================================================================
    struct Quaternion
    {
        float x, y, z, w;

        Quaternion() : x(0), y(0), z(0), w(1) {}
        Quaternion(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

        // Operators
        Quaternion operator*(const Quaternion& q) const
        {
            return Quaternion(
                w * q.x + x * q.w + y * q.z - z * q.y,
                w * q.y - x * q.z + y * q.w + z * q.x,
                w * q.z + x * q.y - y * q.x + z * q.w,
                w * q.w - x * q.x - y * q.y - z * q.z
            );
        }

        Quaternion operator-() const { return Quaternion(-x, -y, -z, -w); }

        // Methods
        float Length() const { return Math::Sqrt(x * x + y * y + z * z + w * w); }
        float LengthSquared() const { return x * x + y * y + z * z + w * w; }
        Quaternion Normalized() const { float len = Length(); return Quaternion(x / len, y / len, z / len, w / len); }
        void Normalize() { *this = Normalized(); }
        Quaternion Conjugate() const { return Quaternion(-x, -y, -z, w); }
        Quaternion Inverse() const { float lenSq = LengthSquared(); return Quaternion(-x / lenSq, -y / lenSq, -z / lenSq, w / lenSq); }

        // Rotate a vector
        Vector3 Rotate(const Vector3& v) const;

        // Convert to matrix
        Matrix4x4 ToMatrix() const;

        // Static factory methods
        static Quaternion Identity();
        static Quaternion FromAxisAngle(const Vector3& axis, float radians);
        static Quaternion FromEuler(float pitch, float yaw, float roll);
        static Quaternion FromMatrix(const Matrix4x4& m);
        static Quaternion Slerp(const Quaternion& a, const Quaternion& b, float t);
        static float Dot(const Quaternion& a, const Quaternion& b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
    };

    //=============================================================================
    // Color (RGBA)
    //=============================================================================
    struct Color
    {
        float r, g, b, a;

        Color() : r(0), g(0), b(0), a(1) {}
        Color(float r, float g, float b, float a = 1.0f) : r(r), g(g), b(b), a(a) {}
        explicit Color(const Vector4& v) : r(v.x), g(v.y), b(v.z), a(v.w) {}
        explicit Color(const Vector3& v, float a = 1.0f) : r(v.x), g(v.y), b(v.z), a(a) {}

        Vector4 ToVector4() const { return Vector4(r, g, b, a); }
        Vector3 ToVector3() const { return Vector3(r, g, b); }

        Color operator+(const Color& c) const { return Color(r + c.r, g + c.g, b + c.b, a + c.a); }
        Color operator*(float s) const { return Color(r * s, g * s, b * s, a * s); }
        Color operator*(const Color& c) const { return Color(r * c.r, g * c.g, b * c.b, a * c.a); }

        static Color Lerp(const Color& a, const Color& b, float t) { return Color(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t); }

        static const Color White;
        static const Color Black;
        static const Color Red;
        static const Color Green;
        static const Color Blue;
        static const Color Yellow;
        static const Color Cyan;
        static const Color Magenta;
        static const Color Gray;
        static const Color LightSteelBlue;
    };

} // namespace Framework
