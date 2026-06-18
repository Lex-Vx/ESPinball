#pragma once

#include <Arduino.h>
#include <math.h>

struct Vec2 {
    float x;
    float y;

    Vec2() : x(0.0f), y(0.0f) {}
    Vec2(float x_, float y_) : x(x_), y(y_) {}

    Vec2 operator+(const Vec2& b) const { return Vec2(x + b.x, y + b.y); }
    Vec2 operator-(const Vec2& b) const { return Vec2(x - b.x, y - b.y); }
    Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
    Vec2 operator/(float s) const { return Vec2(x / s, y / s); }

    Vec2& operator+=(const Vec2& b) { x += b.x; y += b.y; return *this; }
    Vec2& operator-=(const Vec2& b) { x -= b.x; y -= b.y; return *this; }
    Vec2& operator*=(float s) { x *= s; y *= s; return *this; }
};

inline float clampFloat(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

inline float dot(const Vec2& a, const Vec2& b) {
    return a.x * b.x + a.y * b.y;
}

inline float lengthSq(const Vec2& v) {
    return dot(v, v);
}

inline float length(const Vec2& v) {
    return sqrtf(lengthSq(v));
}

inline Vec2 normalize(const Vec2& v) {
    float len = length(v);
    if (len <= 0.00001f) return Vec2(0.0f, 0.0f);
    return v / len;
}

inline Vec2 perpLeft(const Vec2& v) {
    return Vec2(-v.y, v.x);
}

inline Vec2 rotateVec(const Vec2& v, float radians) {
    float c = cosf(radians);
    float s = sinf(radians);
    return Vec2(v.x * c - v.y * s, v.x * s + v.y * c);
}

inline float degToRad(float deg) {
    return deg * 0.017453292519943295f;
}

inline void limitVector(Vec2& v, float maxLen) {
    float ls = lengthSq(v);
    float maxSq = maxLen * maxLen;
    if (ls > maxSq && ls > 0.00001f) {
        float scale = maxLen / sqrtf(ls);
        v *= scale;
    }
}
