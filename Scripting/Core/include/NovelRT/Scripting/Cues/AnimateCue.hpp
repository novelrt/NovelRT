#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/DecisionTreeCue.hpp>

#include <memory>
#include <ranges>
#include <span>
#include <vector>

namespace NovelRT::Scripting::Cues
{
    enum class Easing
    {
        Linear,
        InQuadratic,
        OutQuadratic,
        InOutQuadratic,
        InCubic,
        OutCubic,
        InOutCubic,
        InSine,
        OutSine,
        InOutSine
    };

    enum class AnimationKind
    {
        OneShot,
        Repeating,
        Looping,
    };

    enum class ValueKind
    {
        Target,
        Offset
    };

    template<typename TValue>
    class AnimateCue final : public DecisionTreeCue
    {
    private:
        std::string _speaker;
        std::string _property;
        Easing _easing;
        float _durationSeconds;
        AnimationKind _animationKind;

        TValue _value;
        ValueKind _valueKind;

    public:
        explicit AnimateCue(const std::string& speaker,
                            const std::string& property,
                            Easing easing,
                            float durationInSeconds,
                            AnimationKind animationKind,
                            const TValue& value,
                            ValueKind valueKind)
            : _speaker(std::move(speaker)),
              _property(std::move(property)),
              _easing(easing),
              _durationSeconds(durationInSeconds),
              _animationKind(animationKind),
              _value(std::move(value)),
              _valueKind(valueKind)
        { }

        virtual ~AnimateCue() override = default;

        AnimateCue(const AnimateCue&) = delete;
        AnimateCue(AnimateCue&&) = default;

        AnimateCue& operator=(const AnimateCue&) = delete;
        AnimateCue& operator=(AnimateCue&&) = default;

        [[nodiscard]] std::string GetSpeaker() const noexcept
        {
            return _speaker;
        }

        [[nodiscard]] std::string GetProperty() const noexcept
        {
            return _property;
        }

        [[nodiscard]] Easing GetEasing() const noexcept
        {
            return _easing;
        }

        [[nodiscard]] float GetDuration() const noexcept
        {
            return _durationSeconds;
        }

        [[nodiscard]] AnimationKind GetKind() const noexcept
        {
            return _animationKind;
        }

        [[nodiscard]] const TValue GetValue() const noexcept
        {
            return _value;
        }

        [[nodiscard]] ValueKind GetValueKind() const noexcept
        {
            return _valueKind;
        }

        std::unique_ptr<DecisionTreeCue> Clone() const override
        {
            return std::make_unique<AnimateCue<TValue>>(
                _speaker,
                _property,
                _easing,
                _durationSeconds,
                _animationKind,
                _value,
                _valueKind);
        }
    };
}
