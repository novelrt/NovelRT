#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/DecisionTreeCue.hpp>

#include <string>

namespace NovelRT::Scripting::Cues
{
    class ExitCue final : public DecisionTreeCue
    {
    private:
        std::string _speaker;

    public:
        explicit ExitCue(std::string speaker);
        virtual ~ExitCue() override = default;

        ExitCue(const ExitCue&) = delete;
        ExitCue(ExitCue&&) = default;

        ExitCue& operator=(const ExitCue&) = delete;
        ExitCue& operator=(ExitCue&&) = default;

        const std::string GetSpeaker() const;

        std::unique_ptr<DecisionTreeCue> Clone() const override;
    };
}
