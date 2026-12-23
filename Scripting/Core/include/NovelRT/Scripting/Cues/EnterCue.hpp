#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Maths/GeoVector2F.hpp>
#include <NovelRT/Maths/GeoVector3F.hpp>
#include <NovelRT/Maths/GeoVector4F.hpp>

#include <NovelRT/Scripting/DecisionTreeCue.hpp>

#include <string>

namespace NovelRT::Scripting::Cues
{
    class EnterCue final : public DecisionTreeCue
    {
    public:
        struct Pose
        {
            std::string Name;
            std::string Sprite;
        };

    private:
        std::string _speaker;
        Pose _pose;
        NovelRT::Maths::GeoVector2F _position;
        NovelRT::Maths::GeoVector2F _scale;
        double _rotation;

    public:
        explicit EnterCue(std::string speaker, Pose pose, NovelRT::Maths::GeoVector2F position, NovelRT::Maths::GeoVector2F scale, double rotation);
        virtual ~EnterCue() override = default;

        EnterCue(const EnterCue&) = delete;
        EnterCue(EnterCue&&) = default;

        EnterCue& operator=(const EnterCue&) = delete;
        EnterCue& operator=(EnterCue&&) = default;

        const std::string GetSpeaker() const;
        const Pose& GetPose() const;
        const NovelRT::Maths::GeoVector2F GetPosition() const;
        const NovelRT::Maths::GeoVector2F GetScale() const;
        double GetRotation() const;

        std::unique_ptr<DecisionTreeCue> Clone() const override;
    };
}

