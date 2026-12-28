#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Maths/GeoVector2F.hpp>
#include <NovelRT/Maths/GeoVector3F.hpp>
#include <NovelRT/Maths/GeoVector4F.hpp>

#include <cstdint>

namespace NovelRT::Graphics
{
    class RGBAColour
    {
    private:
        template <typename T>
        [[nodiscard]] constexpr static uint8_t Clamp(T value) noexcept
        {
            if (value <= 0)
            {
                return 0;
            }

            if (value >= 255)
            {
                return 255;
            }

            return uint8_t(value);
        }

        template <typename T>
        [[nodiscard]] inline static RGBAColour FromClamped(T combinedR, T combinedG, T combinedB, T combinedA) noexcept
        {
            return RGBAColour{ Clamp(combinedR), Clamp(combinedG), Clamp(combinedB), Clamp(combinedA) };
        }

    public:
        uint8_t r;
        uint8_t g;
        uint8_t b;
        uint8_t a;

        [[nodiscard]] inline static RGBAColour FromScalar(Maths::GeoVector4F rgba) noexcept
        {
            return 
            {
                static_cast<uint8_t>(int(rgba.x * 255.0f)), 
                static_cast<uint8_t>(int(rgba.y * 255.0f)), 
                static_cast<uint8_t>(int(rgba.z * 255.0f)), 
                static_cast<uint8_t>(int(rgba.w * 255.0f))
            };
        }

        RGBAColour(uint8_t initialR, uint8_t initialG, uint8_t initialB, uint8_t initialA) noexcept
            : r(initialR), g(initialG), b(initialB), a(initialA)
        {
        }

        [[nodiscard]] float getRScalar() const noexcept
        {
            return r / 255.0f;
        }

        [[nodiscard]] float getGScalar() const noexcept
        {
            return g / 255.0f;
        }

        [[nodiscard]] float getBScalar() const noexcept
        {
            return b / 255.0f;
        }

        [[nodiscard]] float getAScalar() const noexcept
        {
            return a / 255.0f;
        }

        [[nodiscard]] inline Maths::GeoVector4F ToScalar() const noexcept
        {
            return Maths::GeoVector4F{ r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f };
        }

        [[nodiscard]] inline bool operator==(const RGBAColour& other) const noexcept
        {
            return r == other.r && g == other.g && b == other.b && a == other.a;
        }

        [[nodiscard]] inline RGBAColour operator+(RGBAColour other) const noexcept
        {
            return 
            {
                static_cast<uint8_t>(r + other.r), 
                static_cast<uint8_t>(g + other.g), 
                static_cast<uint8_t>(b + other.b), 
                static_cast<uint8_t>(a + other.a)
            };
        }

        [[nodiscard]] inline RGBAColour operator-(RGBAColour other) const noexcept
        {
            return 
            {
                static_cast<uint8_t>(r - other.r), 
                static_cast<uint8_t>(g - other.g), 
                static_cast<uint8_t>(b - other.b), 
                static_cast<uint8_t>(a - other.a)
            };
        }

        [[nodiscard]] inline RGBAColour operator*(RGBAColour other) const noexcept
        {
            return 
            {
                static_cast<uint8_t>(r * other.r), 
                static_cast<uint8_t>(g * other.g), 
                static_cast<uint8_t>(b * other.b), 
                static_cast<uint8_t>(a * other.a)
            };
        }

        [[nodiscard]] inline RGBAColour operator/(RGBAColour other) const noexcept
        {
            return 
            {
                static_cast<uint8_t>(r / other.r), 
                static_cast<uint8_t>(g / other.g), 
                static_cast<uint8_t>(b / other.b), 
                static_cast<uint8_t>(a / other.a)
            };
        }

        [[nodiscard]] inline RGBAColour operator+(float other) const noexcept
        {
            return 
            {
                static_cast<uint8_t>(r + other), 
                static_cast<uint8_t>(g + other), 
                static_cast<uint8_t>(b + other), 
                static_cast<uint8_t>(a + other)
            };
        }

        [[nodiscard]] inline RGBAColour operator-(float other) const noexcept
        {
            return 
            {
                static_cast<uint8_t>(r - other), 
                static_cast<uint8_t>(g - other), 
                static_cast<uint8_t>(b - other), 
                static_cast<uint8_t>(a - other)
            };
        }

        [[nodiscard]] inline RGBAColour operator*(float other) const noexcept
        {
            return 
            {
                static_cast<uint8_t>(r * other), 
                static_cast<uint8_t>(g * other), 
                static_cast<uint8_t>(b * other), 
                static_cast<uint8_t>(a * other)
            };
        }

        [[nodiscard]] inline RGBAColour operator/(float other) const noexcept
        {
            return 
            {
                static_cast<uint8_t>(r / other), 
                static_cast<uint8_t>(g / other), 
                static_cast<uint8_t>(b / other), 
                static_cast<uint8_t>(a / other)
            };
        }

        inline RGBAColour& operator+=(RGBAColour other) noexcept
        {
            *this = *this + other;
            return *this;
        }

        inline RGBAColour& operator-=(RGBAColour other) noexcept
        {
            *this = *this - other;
            return *this;
        }

        inline RGBAColour& operator*=(RGBAColour other) noexcept
        {
            *this = *this * other;
            return *this;
        }

        inline RGBAColour& operator/=(RGBAColour other) noexcept
        {
            *this = *this / other;
            return *this;
        }

        inline RGBAColour& operator+=(float other) noexcept
        {
            *this = *this + other;
            return *this;
        }

        inline RGBAColour& operator-=(float other) noexcept
        {
            *this = *this - other;
            return *this;
        }

        inline RGBAColour& operator*=(float other) noexcept
        {
            *this = *this * other;
            return *this;
        }

        inline RGBAColour& operator/=(float other) noexcept
        {
            *this = *this / other;
            return *this;
        }
    };
}
