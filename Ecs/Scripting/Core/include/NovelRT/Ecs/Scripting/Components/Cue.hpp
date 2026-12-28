#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Maths/GeoVector2F.hpp>
#include <NovelRT/Maths/GeoVector3F.hpp>
#include <NovelRT/Maths/GeoVector4F.hpp>

#include <NovelRT/Scripting/Cues/AnimateCue.hpp>

#include <string>
#include <variant>
#include <vector>

namespace NovelRT::Ecs::Scripting::Components
{
    struct AnimateSpritePositionCue
    {
        Maths::GeoVector2F TargetOrOffset;
    };

    struct AnimateSpriteScaleCue
    {
        Maths::GeoVector2F TargetOrOffset;
    };

    struct AnimateSpriteRotationCue
    {
        double TargetOrOffset;
    };

    struct AnimateSpriteTintCue
    {
        Maths::GeoVector4F TargetOrOffset;
    };

    struct AnimateCue
    {
        using TargetDependentInfo = std::variant<
            AnimateSpritePositionCue,
            AnimateSpriteScaleCue,
            AnimateSpriteRotationCue,
            AnimateSpriteTintCue>;

        std::string Speaker;
        std::optional<std::string> Key;
        TargetDependentInfo Target;

        NovelRT::Scripting::Cues::Easing Easing;
        NovelRT::Scripting::Cues::AnimationKind AnimationKind;
        NovelRT::Scripting::Cues::ValueKind ValueKind;

        float DurationSeconds;
    };

//    struct PlaySoundEffectCue
//    {
//        std::string SoundEffect;
//    };

    struct EnterSpeakerCue
    {
        std::string Speaker;
        std::string Pose;
        std::string Sprite;
        Maths::GeoVector2F Position;
        Maths::GeoVector2F Scale;
        double RotationInRadians;
    };

    struct ExitSpeakerCue
    {
        std::string Speaker;
    };

    struct SetPoseCue
    {
        std::string Speaker;
        std::string Pose;
        std::string Sprite;
    };

    struct StopAnimateCue
    {
        std::string Speaker;
        std::optional<std::string> Key;
    };

    using Cue = std::variant<
        AnimateCue,
        EnterSpeakerCue,
        ExitSpeakerCue,
//        PlaySoundEffectCue,
        SetPoseCue,
        StopAnimateCue>;

    struct CueCollection
    {
        std::vector<Cue>* cues;

        inline CueCollection& operator+=(const CueCollection& other)
        {
            delete cues;
            *this = other;
            return *this;
        }

        [[nodiscard]] inline bool operator==(const CueCollection& other) const noexcept
        {
            return cues == other.cues;
        }
    };
}
