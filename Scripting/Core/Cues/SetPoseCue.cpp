// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/Cues/SetPoseCue.hpp>

NovelRT::Scripting::Cues::SetPoseCue::SetPoseCue(std::string speaker, Pose pose)
    : _speaker(speaker), _pose(pose)
{
}

const std::string NovelRT::Scripting::Cues::SetPoseCue::GetSpeaker() const
{
    return _speaker;
}

auto NovelRT::Scripting::Cues::SetPoseCue::GetPose() const -> const Pose&
{
    return _pose;
}

auto NovelRT::Scripting::Cues::SetPoseCue::Clone() const -> std::unique_ptr<DecisionTreeCue>
{
    return std::make_unique<SetPoseCue>(_speaker, _pose);
}
