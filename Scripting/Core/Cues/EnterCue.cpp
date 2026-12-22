// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/Cues/EnterCue.hpp>

NovelRT::Scripting::Cues::EnterCue::EnterCue(std::string speaker, Pose pose, NovelRT::Maths::GeoVector2F position, NovelRT::Maths::GeoVector2F scale, double rotation)
    : _speaker(speaker), _pose(pose), _position(position), _scale(scale), _rotation(rotation)
{
}

const std::string NovelRT::Scripting::Cues::EnterCue::GetSpeaker() const
{
    return _speaker;
}

auto NovelRT::Scripting::Cues::EnterCue::GetPose() const -> const Pose&
{
    return _pose;
}

const NovelRT::Maths::GeoVector2F NovelRT::Scripting::Cues::EnterCue::GetPosition() const
{
    return _position;
}

const NovelRT::Maths::GeoVector2F NovelRT::Scripting::Cues::EnterCue::GetScale() const
{
    return _scale;
}

double NovelRT::Scripting::Cues::EnterCue::GetRotation() const
{
    return _rotation;
}

auto NovelRT::Scripting::Cues::EnterCue::Clone() const -> std::unique_ptr<DecisionTreeCue>
{
    return std::make_unique<EnterCue>(_speaker, _pose, _position, _scale, _rotation);
}

