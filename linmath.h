#ifndef LINMATH_H
#define LINMATH_H

#include <cmath>

struct Vec2 {
    float x, y;
    Vec2() : x(0), y(0) {}
    Vec2(float x, float y) : x(x), y(y) {}
    Vec2 operator+(const Vec2& o) const { return Vec2(x + o.x, y + o.y); }
    Vec2 operator-(const Vec2& o) const { return Vec2(x - o.x, y - o.y); }
    Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
    Vec2 operator/(float s) const { return Vec2(x / s, y / s); }
};

inline float Dot(const Vec2& a, const Vec2& b) {
    return a.x * b.x + a.y * b.y;
}

inline float Cross2D(const Vec2& a, const Vec2& b) {
    return a.x * b.y - a.y * b.x;
}

inline float Length(const Vec2& v) {
    return sqrtf(v.x * v.x + v.y * v.y);
}

inline float LengthSq(const Vec2& v) {
    return v.x * v.x + v.y * v.y;
}

inline Vec2 Normalize(const Vec2& v) {
    float len = Length(v);
    if (len < 0.0001f) return Vec2(0, 0);
    return v / len;
}

inline Vec2 Project(const Vec2& v, const Vec2& onto) {
    float ontoLenSq = LengthSq(onto);
    if (ontoLenSq < 0.0001f) return Vec2(0, 0);
    float scale = Dot(v, onto) / ontoLenSq;
    return onto * scale;
}

struct Mat3 {
    float m[3][3];
    Mat3() {
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                m[i][j] = (i == j) ? 1.0f : 0.0f;
    }

    static Mat3 Identity() { return Mat3(); }
    static Mat3 Scale(float sx, float sy) { Mat3 r; r.m[0][0] = sx; r.m[1][1] = sy; return r; }
    static Mat3 Rotate(float angleDeg) {
        float a = angleDeg * 3.14159265f / 180.0f;
        float c = cosf(a), s = sinf(a);
        Mat3 r;
        r.m[0][0] = c;  r.m[0][1] = -s;
        r.m[1][0] = s;  r.m[1][1] = c;
        return r;
    }
    static Mat3 ShearX(float k) { Mat3 r; r.m[0][0] = 1; r.m[0][1] = k; r.m[1][0] = 0; r.m[1][1] = 1; return r; }
    static Mat3 ShearY(float k) { Mat3 r; r.m[0][0] = 1; r.m[0][1] = 0; r.m[1][0] = k; r.m[1][1] = 1; return r; }
    static Mat3 ReflectX() { Mat3 r; r.m[0][0] = 1; r.m[0][1] = 0; r.m[1][0] = 0; r.m[1][1] = -1; return r; }
    static Mat3 ReflectY() { Mat3 r; r.m[0][0] = -1; r.m[0][1] = 0; r.m[1][0] = 0; r.m[1][1] = 1; return r; }
    static Mat3 ReflectOrigin() { Mat3 r; r.m[0][0] = -1; r.m[0][1] = 0; r.m[1][0] = 0; r.m[1][1] = -1; return r; }
    static Mat3 ReflectLineYX() { Mat3 r; r.m[0][0] = 0; r.m[0][1] = 1; r.m[1][0] = 1; r.m[1][1] = 0; return r; }
    static Mat3 Translate(float tx, float ty) { Mat3 r; r.m[0][2] = tx; r.m[1][2] = ty; return r; }
    static Mat3 ProjectionX() { Mat3 r; r.m[0][0] = 1; r.m[0][1] = 0; r.m[1][0] = 0; r.m[1][1] = 0; return r; }
    static Mat3 ProjectionY() { Mat3 r; r.m[0][0] = 0; r.m[0][1] = 0; r.m[1][0] = 0; r.m[1][1] = 1; return r; }

    Vec2 TransformPoint(float x, float y) const {
        return Vec2(m[0][0]*x + m[0][1]*y + m[0][2], m[1][0]*x + m[1][1]*y + m[1][2]);
    }
    Vec2 TransformVector(float x, float y) const {
        return Vec2(m[0][0]*x + m[0][1]*y, m[1][0]*x + m[1][1]*y);
    }
    float Determinant2x2() const {
        return m[0][0]*m[1][1] - m[0][1]*m[1][0];
    }
};

inline Mat3 operator*(const Mat3& a, const Mat3& b) {
    Mat3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r.m[i][j] = a.m[i][0]*b.m[0][j] + a.m[i][1]*b.m[1][j] + a.m[i][2]*b.m[2][j];
    return r;
}

inline Mat3 Lerp(const Mat3& a, const Mat3& b, float t) {
    Mat3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r.m[i][j] = a.m[i][j] + (b.m[i][j] - a.m[i][j]) * t;
    return r;
}

// Inverse of the linear 2x2 part (ignores translation)
inline Mat3 Inverse2x2(const Mat3& mat) {
    float det = mat.Determinant2x2();
    Mat3 r;
    if (fabsf(det) < 0.0001f) return r; // singular, return identity
    float invDet = 1.0f / det;
    r.m[0][0] =  mat.m[1][1] * invDet;
    r.m[0][1] = -mat.m[0][1] * invDet;
    r.m[1][0] = -mat.m[1][0] * invDet;
    r.m[1][1] =  mat.m[0][0] * invDet;
    return r;
}

// Full affine inverse (for translation too)
inline Mat3 InverseAffine(const Mat3& mat) {
    float det = mat.Determinant2x2();
    Mat3 r;
    if (fabsf(det) < 0.0001f) return r;
    float invDet = 1.0f / det;
    r.m[0][0] =  mat.m[1][1] * invDet;
    r.m[0][1] = -mat.m[0][1] * invDet;
    r.m[1][0] = -mat.m[1][0] * invDet;
    r.m[1][1] =  mat.m[0][0] * invDet;
    r.m[0][2] = -(r.m[0][0]*mat.m[0][2] + r.m[0][1]*mat.m[1][2]);
    r.m[1][2] = -(r.m[1][0]*mat.m[0][2] + r.m[1][1]*mat.m[1][2]);
    return r;
}

// Solve A*x = b using Cramer's rule for 2x2
inline Vec2 SolveCramer2x2(const Mat3& A, const Vec2& b) {
    float D = A.Determinant2x2();
    if (fabsf(D) < 0.0001f) return Vec2(0, 0);
    float Dx = b.x * A.m[1][1] - A.m[0][1] * b.y;
    float Dy = A.m[0][0] * b.y - b.x * A.m[1][0];
    return Vec2(Dx / D, Dy / D);
}

// Compute eigenvalues of the 2x2 linear part. Returns true if real eigenvalues exist.
inline bool Eigenvalues2x2(const Mat3& A, float& l1, float& l2) {
    float a = A.m[0][0], b = A.m[0][1];
    float c = A.m[1][0], d = A.m[1][1];
    float trace = a + d;
    float det = a*d - b*c;
    float disc = trace*trace - 4.0f*det;
    if (disc < 0) return false;
    float sqrtDisc = sqrtf(disc);
    l1 = (trace + sqrtDisc) * 0.5f;
    l2 = (trace - sqrtDisc) * 0.5f;
    return true;
}

// Compute one eigenvector for a given real eigenvalue
inline Vec2 Eigenvector2x2(const Mat3& A, float lambda) {
    float a = A.m[0][0] - lambda;
    float b = A.m[0][1];
    float c = A.m[1][0];
    float d = A.m[1][1] - lambda;
    // Solve [a b; c d] * [x; y] = [0; 0]
    Vec2 ev;
    if (fabsf(b) > 0.0001f) {
        ev = Vec2(b, -a);
    } else if (fabsf(c) > 0.0001f) {
        ev = Vec2(-d, c);
    } else if (fabsf(a) > 0.0001f) {
        ev = Vec2(-b / a, 1.0f);
    } else {
        ev = Vec2(1, 0);
    }
    return Normalize(ev);
}

#endif
