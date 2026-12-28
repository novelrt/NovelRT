// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/Cues/StopAnimationCue.hpp>

NovelRT::Scripting::Cues::StopAnimationCue::StopAnimationCue(const std::string& speaker,
                                                             const std::optional<std::string>& key)
    : _speaker(std::move(speaker)),
      _key(std::move(key))
{ }

[[nodiscard]] std::string NovelRT::Scripting::Cues::StopAnimationCue::GetSpeaker() const noexcept
{
    return _speaker;
}


[[nodiscard]] std::optional<std::string> NovelRT::Scripting::Cues::StopAnimationCue::GetKey() const noexcept
{
    return _key;
}

auto NovelRT::Scripting::Cues::StopAnimationCue::Clone() const -> std::unique_ptr<DecisionTreeCue>
{

    return std::make_unique<StopAnimationCue>(_speaker, _key);
}
