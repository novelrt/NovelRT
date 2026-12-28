#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/DecisionTreeCue.hpp>

#include <optional>
#include <string>

namespace NovelRT::Scripting::Cues
{
    class StopAnimationCue final : public DecisionTreeCue
    {
    private:
        std::string _speaker;
        std::optional<std::string> _key;

    public:
        explicit StopAnimationCue(const std::string& speaker,
                            const std::optional<std::string>& key);

        virtual ~StopAnimationCue() override = default;

        StopAnimationCue(const StopAnimationCue&) = delete;
        StopAnimationCue(StopAnimationCue&&) = default;

        StopAnimationCue& operator=(const StopAnimationCue&) = delete;
        StopAnimationCue& operator=(StopAnimationCue&&) = default;

        [[nodiscard]] std::string GetSpeaker() const noexcept;

        [[nodiscard]] std::optional<std::string> GetKey() const noexcept;

        std::unique_ptr<DecisionTreeCue> Clone() const override;
    };
}
