//***************************************************************************************
// Math.cpp
// 
// Implementation of platform-agnostic math library.
//***************************************************************************************

#include "Math/Math.hpp"

namespace Framework
{
    //=============================================================================
    // Vector2 Static Constants
    //=============================================================================
    const Vector2 Vector2::Zero(0, 0);
    const Vector2 Vector2::One(1, 1);
    const Vector2 Vector2::UnitX(1, 0);
    const Vector2 Vector2::UnitY(0, 1);

    //=============================================================================
    // Vector3 Static Constants
    //=============================================================================
    const Vector3 Vector3::Zero(0, 0, 0);
    const Vector3 Vector3::One(1, 1, 1);
    const Vector3 Vector3::UnitX(1, 0, 0);
    const Vector3 Vector3::UnitY(0, 1, 0);
    const Vector3 Vector3::UnitZ(0, 0, 1);
    const Vector3 Vector3::Up(0, 1, 0);
    const Vector3 Vector3::Down(0, -1, 0);
    const Vector3 Vector3::Forward(0, 0, 1);   // Left-handed: +Z is forward
    const Vector3 Vector3::Back(0, 0, -1);
    const Vector3 Vector3::Left(-1, 0, 0);
    const Vector3 Vector3::Right(1, 0, 0);

    //=============================================================================
    // Vector4 Static Constants
    //=============================================================================
    const Vector4 Vector4::Zero(0, 0, 0, 0);
    const Vector4 Vector4::One(1, 1, 1, 1);
    const Vector4 Vector4::UnitX(1, 0, 0, 0);
    const Vector4 Vector4::UnitY(0, 1, 0, 0);
    const Vector4 Vector4::UnitZ(0, 0, 1, 0);
    const Vector4 Vector4::UnitW(0, 0, 0, 1);

    //=============================================================================
    // Color Static Constants
    //=============================================================================
    const Color Color::White(1, 1, 1, 1);
    const Color Color::Black(0, 0, 0, 1);
    const Color Color::Red(1, 0, 0, 1);
    const Color Color::Green(0, 1, 0, 1);
    const Color Color::Blue(0, 0, 1, 1);
    const Color Color::Yellow(1, 1, 0, 1);
    const Color Color::Cyan(0, 1, 1, 1);
    const Color Color::Magenta(1, 0, 1, 1);
    const Color Color::Gray(0.5f, 0.5f, 0.5f, 1);
    const Color Color::LightSteelBlue(0.69f, 0.77f, 0.87f, 1);

    //=============================================================================
    // Matrix4x4 Implementation
    //=============================================================================
    float Matrix4x4::Determinant() const
    {
        // Using cofactor expansion along first row
        float a = m[0][0], b = m[0][1], c = m[0][2], d = m[0][3];
        float e = m[1][0], f = m[1][1], g = m[1][2], h = m[1][3];
        float i = m[2][0], j = m[2][1], k = m[2][2], l = m[2][3];
        float n = m[3][0], o = m[3][1], p = m[3][2], q = m[3][3];

        float kq_lp = k * q - l * p;
        float jq_lo = j * q - l * o;
        float jp_ko = j * p - k * o;
        float iq_ln = i * q - l * n;
        float ip_kn = i * p - k * n;
        float io_jn = i * o - j * n;

        return a * (f * kq_lp - g * jq_lo + h * jp_ko)
             - b * (e * kq_lp - g * iq_ln + h * ip_kn)
             + c * (e * jq_lo - f * iq_ln + h * io_jn)
             - d * (e * jp_ko - f * ip_kn + g * io_jn);
    }

    Matrix4x4 Matrix4x4::Inverse() const
    {
        float a = m[0][0], b = m[0][1], c = m[0][2], d = m[0][3];
        float e = m[1][0], f = m[1][1], g = m[1][2], h = m[1][3];
        float i = m[2][0], j = m[2][1], k = m[2][2], l = m[2][3];
        float n = m[3][0], o = m[3][1], p = m[3][2], q = m[3][3];

        float kq_lp = k * q - l * p;
        float jq_lo = j * q - l * o;
        float jp_ko = j * p - k * o;
        float iq_ln = i * q - l * n;
        float ip_kn = i * p - k * n;
        float io_jn = i * o - j * n;

        float gq_hp = g * q - h * p;
        float fq_ho = f * q - h * o;
        float fp_go = f * p - g * o;
        float eq_hn = e * q - h * n;
        float ep_gn = e * p - g * n;
        float eo_fn = e * o - f * n;

        float gl_hk = g * l - h * k;
        float fl_hj = f * l - h * j;
        float fk_gj = f * k - g * j;
        float el_hi = e * l - h * i;
        float ek_gi = e * k - g * i;
        float ej_fi = e * j - f * i;

        Matrix4x4 result;
        result.m[0][0] =  (f * kq_lp - g * jq_lo + h * jp_ko);
        result.m[0][1] = -(b * kq_lp - c * jq_lo + d * jp_ko);
        result.m[0][2] =  (b * gq_hp - c * fq_ho + d * fp_go);
        result.m[0][3] = -(b * gl_hk - c * fl_hj + d * fk_gj);

        result.m[1][0] = -(e * kq_lp - g * iq_ln + h * ip_kn);
        result.m[1][1] =  (a * kq_lp - c * iq_ln + d * ip_kn);
        result.m[1][2] = -(a * gq_hp - c * eq_hn + d * ep_gn);
        result.m[1][3] =  (a * gl_hk - c * el_hi + d * ek_gi);

        result.m[2][0] =  (e * jq_lo - f * iq_ln + h * io_jn);
        result.m[2][1] = -(a * jq_lo - b * iq_ln + d * io_jn);
        result.m[2][2] =  (a * fq_ho - b * eq_hn + d * eo_fn);
        result.m[2][3] = -(a * fl_hj - b * el_hi + d * ej_fi);

        result.m[3][0] = -(e * jp_ko - f * ip_kn + g * io_jn);
        result.m[3][1] =  (a * jp_ko - b * ip_kn + c * io_jn);
        result.m[3][2] = -(a * fp_go - b * ep_gn + c * eo_fn);
        result.m[3][3] =  (a * fk_gj - b * ek_gi + c * ej_fi);

        float det = a * result.m[0][0] + b * result.m[1][0] + c * result.m[2][0] + d * result.m[3][0];
        float invDet = 1.0f / det;

        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 4; ++col)
                result.m[row][col] *= invDet;

        return result;
    }

    Matrix4x4 Matrix4x4::Identity()
    {
        return Matrix4x4();
    }

    Matrix4x4 Matrix4x4::Translation(float x, float y, float z)
    {
        return Matrix4x4(
            1, 0, 0, x,
            0, 1, 0, y,
            0, 0, 1, z,
            0, 0, 0, 1
        );
    }

    Matrix4x4 Matrix4x4::Translation(const Vector3& t)
    {
        return Translation(t.x, t.y, t.z);
    }

    Matrix4x4 Matrix4x4::Scaling(float x, float y, float z)
    {
        return Matrix4x4(
            x, 0, 0, 0,
            0, y, 0, 0,
            0, 0, z, 0,
            0, 0, 0, 1
        );
    }

    Matrix4x4 Matrix4x4::Scaling(const Vector3& s)
    {
        return Scaling(s.x, s.y, s.z);
    }

    Matrix4x4 Matrix4x4::Scaling(float s)
    {
        return Scaling(s, s, s);
    }

    Matrix4x4 Matrix4x4::RotationX(float radians)
    {
        float c = Math::Cos(radians);
        float s = Math::Sin(radians);
        return Matrix4x4(
            1, 0,  0, 0,
            0, c, -s, 0,
            0, s,  c, 0,
            0, 0,  0, 1
        );
    }

    Matrix4x4 Matrix4x4::RotationY(float radians)
    {
        float c = Math::Cos(radians);
        float s = Math::Sin(radians);
        return Matrix4x4(
             c, 0, s, 0,
             0, 1, 0, 0,
            -s, 0, c, 0,
             0, 0, 0, 1
        );
    }

    Matrix4x4 Matrix4x4::RotationZ(float radians)
    {
        float c = Math::Cos(radians);
        float s = Math::Sin(radians);
        return Matrix4x4(
            c, -s, 0, 0,
            s,  c, 0, 0,
            0,  0, 1, 0,
            0,  0, 0, 1
        );
    }

    Matrix4x4 Matrix4x4::RotationAxis(const Vector3& axis, float radians)
    {
        Vector3 n = axis.Normalized();
        float c = Math::Cos(radians);
        float s = Math::Sin(radians);
        float t = 1.0f - c;

        return Matrix4x4(
            t * n.x * n.x + c,        t * n.x * n.y - s * n.z,  t * n.x * n.z + s * n.y, 0,
            t * n.x * n.y + s * n.z,  t * n.y * n.y + c,        t * n.y * n.z - s * n.x, 0,
            t * n.x * n.z - s * n.y,  t * n.y * n.z + s * n.x,  t * n.z * n.z + c,       0,
            0,                        0,                        0,                       1
        );
    }

    Matrix4x4 Matrix4x4::LookAtLH(const Vector3& eye, const Vector3& target, const Vector3& up)
    {
        Vector3 zAxis = (target - eye).Normalized();
        Vector3 xAxis = Vector3::Cross(up, zAxis).Normalized();
        Vector3 yAxis = Vector3::Cross(zAxis, xAxis);

        float tx = -Vector3::Dot(xAxis, eye);
        float ty = -Vector3::Dot(yAxis, eye);
        float tz = -Vector3::Dot(zAxis, eye);

        return Matrix4x4(
            xAxis.x, yAxis.x, zAxis.x, 0,
            xAxis.y, yAxis.y, zAxis.y, 0,
            xAxis.z, yAxis.z, zAxis.z, 0,
            tx,      ty,      tz,      1
        );
    }

    Matrix4x4 Matrix4x4::PerspectiveFovLH(float fovY, float aspect, float nearZ, float farZ)
    {
        float tanHalfFov = Math::Tan(fovY * 0.5f);
        float h = 1.0f / tanHalfFov;
        float w = h / aspect;
        float range = farZ / (farZ - nearZ);

        return Matrix4x4(
            w, 0, 0,                   0,
            0, h, 0,                   0,
            0, 0, range,               1,
            0, 0, -range * nearZ,      0
        );
    }

    Matrix4x4 Matrix4x4::OrthographicLH(float width, float height, float nearZ, float farZ)
    {
        float range = 1.0f / (farZ - nearZ);

        return Matrix4x4(
            2.0f / width, 0,             0,               0,
            0,            2.0f / height, 0,               0,
            0,            0,             range,           0,
            0,            0,             -range * nearZ,  1
        );
    }

    //=============================================================================
    // Quaternion Implementation
    //=============================================================================
    Vector3 Quaternion::Rotate(const Vector3& v) const
    {
        // q * v * q^-1
        Vector3 qv(x, y, z);
        Vector3 uv = Vector3::Cross(qv, v);
        Vector3 uuv = Vector3::Cross(qv, uv);
        return v + ((uv * w) + uuv) * 2.0f;
    }

    Matrix4x4 Quaternion::ToMatrix() const
    {
        float xx = x * x, yy = y * y, zz = z * z;
        float xy = x * y, xz = x * z, yz = y * z;
        float wx = w * x, wy = w * y, wz = w * z;

        return Matrix4x4(
            1 - 2 * (yy + zz),     2 * (xy - wz),         2 * (xz + wy),         0,
            2 * (xy + wz),         1 - 2 * (xx + zz),     2 * (yz - wx),         0,
            2 * (xz - wy),         2 * (yz + wx),         1 - 2 * (xx + yy),     0,
            0,                     0,                     0,                     1
        );
    }

    Quaternion Quaternion::Identity()
    {
        return Quaternion(0, 0, 0, 1);
    }

    Quaternion Quaternion::FromAxisAngle(const Vector3& axis, float radians)
    {
        float halfAngle = radians * 0.5f;
        float s = Math::Sin(halfAngle);
        Vector3 n = axis.Normalized();
        return Quaternion(n.x * s, n.y * s, n.z * s, Math::Cos(halfAngle));
    }

    Quaternion Quaternion::FromEuler(float pitch, float yaw, float roll)
    {
        float cp = Math::Cos(pitch * 0.5f);
        float sp = Math::Sin(pitch * 0.5f);
        float cy = Math::Cos(yaw * 0.5f);
        float sy = Math::Sin(yaw * 0.5f);
        float cr = Math::Cos(roll * 0.5f);
        float sr = Math::Sin(roll * 0.5f);

        return Quaternion(
            sr * cp * cy - cr * sp * sy,
            cr * sp * cy + sr * cp * sy,
            cr * cp * sy - sr * sp * cy,
            cr * cp * cy + sr * sp * sy
        );
    }

    Quaternion Quaternion::FromMatrix(const Matrix4x4& m)
    {
        float trace = m[0][0] + m[1][1] + m[2][2];
        Quaternion q;

        if (trace > 0)
        {
            float s = Math::Sqrt(trace + 1.0f) * 2.0f;
            q.w = 0.25f * s;
            q.x = (m[2][1] - m[1][2]) / s;
            q.y = (m[0][2] - m[2][0]) / s;
            q.z = (m[1][0] - m[0][1]) / s;
        }
        else if (m[0][0] > m[1][1] && m[0][0] > m[2][2])
        {
            float s = Math::Sqrt(1.0f + m[0][0] - m[1][1] - m[2][2]) * 2.0f;
            q.w = (m[2][1] - m[1][2]) / s;
            q.x = 0.25f * s;
            q.y = (m[0][1] + m[1][0]) / s;
            q.z = (m[0][2] + m[2][0]) / s;
        }
        else if (m[1][1] > m[2][2])
        {
            float s = Math::Sqrt(1.0f + m[1][1] - m[0][0] - m[2][2]) * 2.0f;
            q.w = (m[0][2] - m[2][0]) / s;
            q.x = (m[0][1] + m[1][0]) / s;
            q.y = 0.25f * s;
            q.z = (m[1][2] + m[2][1]) / s;
        }
        else
        {
            float s = Math::Sqrt(1.0f + m[2][2] - m[0][0] - m[1][1]) * 2.0f;
            q.w = (m[1][0] - m[0][1]) / s;
            q.x = (m[0][2] + m[2][0]) / s;
            q.y = (m[1][2] + m[2][1]) / s;
            q.z = 0.25f * s;
        }

        return q.Normalized();
    }

    Quaternion Quaternion::Slerp(const Quaternion& a, const Quaternion& b, float t)
    {
        float dot = Dot(a, b);
        Quaternion b2 = b;

        // If dot < 0, negate one quaternion to take shorter path
        if (dot < 0)
        {
            b2 = -b;
            dot = -dot;
        }

        // If very close, use linear interpolation
        if (dot > 0.9995f)
        {
            return Quaternion(
                a.x + t * (b2.x - a.x),
                a.y + t * (b2.y - a.y),
                a.z + t * (b2.z - a.z),
                a.w + t * (b2.w - a.w)
            ).Normalized();
        }

        float theta = Math::Acos(dot);
        float sinTheta = Math::Sin(theta);
        float wa = Math::Sin((1.0f - t) * theta) / sinTheta;
        float wb = Math::Sin(t * theta) / sinTheta;

        return Quaternion(
            wa * a.x + wb * b2.x,
            wa * a.y + wb * b2.y,
            wa * a.z + wb * b2.z,
            wa * a.w + wb * b2.w
        );
    }

} // namespace Framework
