// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/Cues/ExitCue.hpp>

NovelRT::Scripting::Cues::ExitCue::ExitCue(std::string speaker)
: _speaker(speaker)
{
}

const std::string NovelRT::Scripting::Cues::ExitCue::GetSpeaker() const
{
    return _speaker;
}

auto NovelRT::Scripting::Cues::ExitCue::Clone() const -> std::unique_ptr<DecisionTreeCue>
{
    return std::make_unique<ExitCue>(_speaker);
}

