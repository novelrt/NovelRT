// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentView.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>

#include <NovelRT/Ecs/Animation/Tween.hpp>

#include <NovelRT/Ecs/Scripting/Components/ActiveDecisionTree.hpp>
#include <NovelRT/Ecs/Scripting/Components/ContinueDecisionTree.hpp>
#include <NovelRT/Ecs/Scripting/Components/Cue.hpp>
#include <NovelRT/Ecs/Scripting/DecisionTreeStateManager.hpp>
#include <NovelRT/Ecs/Scripting/StepSystems/TriggerCueStepSystem.hpp>

#include <NovelRT/Exceptions/InvalidOperationException.hpp>

#include <NovelRT/Maths/GeoVector2F.hpp>
#include <NovelRT/Maths/GeoVector3F.hpp>
#include <NovelRT/Maths/GeoVector4F.hpp>

#include <NovelRT/Scripting/Cues/AnimateCue.hpp>
#include <NovelRT/Scripting/Cues/CompoundCue.hpp>
#include <NovelRT/Scripting/Cues/EnterCue.hpp>
#include <NovelRT/Scripting/Cues/ExitCue.hpp>
//#include <NovelRT/Scripting/Cues/PlaySoundEffectCue.hpp>
#include <NovelRT/Scripting/Cues/SetPoseCue.hpp>
#include <NovelRT/Scripting/Cues/StopAnimationCue.hpp>
#include <NovelRT/Scripting/DecisionTreeStatus.hpp>
#include <NovelRT/Scripting/Statuses/TriggerCue.hpp>

#include <algorithm>
#include <limits>

static NovelRT::Ecs::Scripting::Components::AnimateCue HandleTween(const NovelRT::Scripting::Cues::AnimateCue<double>* cue)
{
    auto property = cue->GetProperty();
    if (property == "rotation")
    {
        return NovelRT::Ecs::Scripting::Components::AnimateCue{
            .Speaker = cue->GetSpeaker(),
            .Key = cue->GetKey(),
            .Target = NovelRT::Ecs::Scripting::Components::AnimateSpriteRotationCue{
                .TargetOrOffset = cue->GetValue()
            },
            .Easing = cue->GetEasing(),
            .AnimationKind = cue->GetKind(),
            .ValueKind = cue->GetValueKind(),
            .DurationSeconds = cue->GetDuration()
        };
    }

    throw NovelRT::Exceptions::InvalidOperationException("Unknown property " + property);
}

static NovelRT::Ecs::Scripting::Components::AnimateCue HandleTween(const NovelRT::Scripting::Cues::AnimateCue<NovelRT::Maths::GeoVector2F>* cue)
{
    auto property = cue->GetProperty();
    if (property == "position")
    {
        return NovelRT::Ecs::Scripting::Components::AnimateCue{
            .Speaker = cue->GetSpeaker(),
            .Key = cue->GetKey(),
            .Target = NovelRT::Ecs::Scripting::Components::AnimateSpritePositionCue{
                .TargetOrOffset = cue->GetValue()
            },
            .Easing = cue->GetEasing(),
            .AnimationKind = cue->GetKind(),
            .ValueKind = cue->GetValueKind(),
            .DurationSeconds = cue->GetDuration()
        };
    }
    else if (property == "scale")
    {
        return NovelRT::Ecs::Scripting::Components::AnimateCue{
            .Speaker = cue->GetSpeaker(),
            .Key = cue->GetKey(),
            .Target = NovelRT::Ecs::Scripting::Components::AnimateSpriteScaleCue{
                .TargetOrOffset = cue->GetValue()
            },
            .Easing = cue->GetEasing(),
            .AnimationKind = cue->GetKind(),
            .ValueKind = cue->GetValueKind(),
            .DurationSeconds = cue->GetDuration()
        };
    }

    throw NovelRT::Exceptions::InvalidOperationException("Unknown property " + property);
}

static NovelRT::Ecs::Scripting::Components::AnimateCue HandleTween(const NovelRT::Scripting::Cues::AnimateCue<NovelRT::Maths::GeoVector3F>* cue)
{
    throw NovelRT::Exceptions::InvalidOperationException("Unknown property " + cue->GetProperty());
}

static NovelRT::Ecs::Scripting::Components::AnimateCue HandleTween(const NovelRT::Scripting::Cues::AnimateCue<NovelRT::Maths::GeoVector4F>* cue)
{
    auto property = cue->GetProperty();
    if (property == "tint")
    {
        return NovelRT::Ecs::Scripting::Components::AnimateCue{
            .Speaker = cue->GetSpeaker(),
            .Key = cue->GetKey(),
            .Target = NovelRT::Ecs::Scripting::Components::AnimateSpriteTintCue{
                .TargetOrOffset = cue->GetValue()
            },
            .Easing = cue->GetEasing(),
            .AnimationKind = cue->GetKind(),
            .ValueKind = cue->GetValueKind(),
            .DurationSeconds = cue->GetDuration()
        };
    }

    throw NovelRT::Exceptions::InvalidOperationException("Unknown property " + cue->GetProperty());
}

static void ProcessCue(std::vector<NovelRT::Ecs::Scripting::Components::Cue>& output, const NovelRT::Scripting::DecisionTreeCue* cue)
{
    if (auto* animateDouble = dynamic_cast<const NovelRT::Scripting::Cues::AnimateCue<double>*>(cue))
    {
        output.push_back(HandleTween(animateDouble));
    }
    else if (auto* animateVec2 = dynamic_cast<const NovelRT::Scripting::Cues::AnimateCue<NovelRT::Maths::GeoVector2F>*>(cue))
    {
        output.push_back(HandleTween(animateVec2));
    }
    else if (auto* animateVec3 = dynamic_cast<const NovelRT::Scripting::Cues::AnimateCue<NovelRT::Maths::GeoVector3F>*>(cue))
    {
        output.push_back(HandleTween(animateVec3));
    }
    else if (auto* animateVec4 = dynamic_cast<const NovelRT::Scripting::Cues::AnimateCue<NovelRT::Maths::GeoVector4F>*>(cue))
    {
        output.push_back(HandleTween(animateVec4));
    }

    else if (auto* compound = dynamic_cast<const NovelRT::Scripting::Cues::CompoundCue*>(cue))
    {
        for (const auto& member : compound->Children())
        {
            ProcessCue(output, member);
        }
    }

    else if (auto* enter = dynamic_cast<const NovelRT::Scripting::Cues::EnterCue*>(cue))
    {
        output.push_back(NovelRT::Ecs::Scripting::Components::EnterSpeakerCue{
            .Speaker = enter->GetSpeaker(),
            .Pose = enter->GetPose().Name,
            .Sprite = enter->GetPose().Sprite,
            .Position = enter->GetPosition(),
            .Scale = enter->GetScale(),
            .RotationInRadians = enter->GetRotation()
        });
    }
    else if (auto* exit = dynamic_cast<const NovelRT::Scripting::Cues::ExitCue*>(cue))
    {
        output.push_back(NovelRT::Ecs::Scripting::Components::ExitSpeakerCue{
            .Speaker = exit->GetSpeaker(),
        });
    }

//    else if (auto* playSfx = dynamic_cast<const NovelRT::Scripting::Cues::PlaySoundEffectCue*>(cue))
//    {
//        // TODO: this
//    }

    else if (auto* setPose = dynamic_cast<const NovelRT::Scripting::Cues::SetPoseCue*>(cue))
    {
        output.push_back(NovelRT::Ecs::Scripting::Components::SetPoseCue{
                             .Speaker = setPose->GetSpeaker(),
                             .Pose = setPose->GetPose().Name,
                             .Sprite = setPose->GetPose().Sprite
                         });
    }

    else if (auto* stopAnimate = dynamic_cast<const NovelRT::Scripting::Cues::StopAnimationCue*>(cue))
    {
        output.push_back(NovelRT::Ecs::Scripting::Components::StopAnimateCue{
            .Speaker = stopAnimate->GetSpeaker(),
            .Key = stopAnimate->GetKey()
        });
    }
}

NovelRT::Ecs::Scripting::TriggerCueStepSystem::TriggerCueStepSystem(DecisionTreeStateManager& stateManager,
                                                            SystemScheduler& scheduler)
: NovelRT::Ecs::Scripting::DecisionTreeStepSystem(stateManager)
{
    auto& cache = scheduler.GetComponentCache();

    cache.RegisterComponentType<Components::CueCollection>("NovelRT::Ecs::Scripting::CueCollection");

    stateManager.RegisterStateHandler(
        [](auto& status, auto& catalogue, auto entityId)
        {
            auto [cueCollection] = catalogue.template GetComponentViews<Components::CueCollection>();

            if (auto* cue = dynamic_cast<NovelRT::Scripting::Statuses::TriggerCue*>(status.get()))
            {
                std::vector<NovelRT::Ecs::Scripting::Components::Cue>* cues = new std::vector<NovelRT::Ecs::Scripting::Components::Cue>;
                ProcessCue(*cues, cue->GetCue());

                cueCollection.PushComponentUpdateInstruction(entityId, Components::CueCollection{cues});
            }

            return false;
        });
}

void NovelRT::Ecs::Scripting::TriggerCueStepSystem::Update(Timing::Timestamp /* now */, Timing::Timestamp::duration /* delta */, Catalogue catalogue)
{
    // TODO: it would be nice to express this query as "has all of these"
    auto [decisionTrees, cueComponents] = catalogue.GetComponentViews<Components::ActiveDecisionTree, Components::CueCollection>();

    for (auto [entity, _] : cueComponents)
    {
        if (!decisionTrees.HasComponent(entity))
        {
            continue;
        }

        auto* decisionTree = decisionTrees.GetComponent(entity).decisionTree;
        if (auto* triggerCue = dynamic_cast<NovelRT::Scripting::Statuses::TriggerCue*>(decisionTree->get()))
        {
            cueComponents.RemoveComponent(entity);
            Continue(catalogue, entity, triggerCue->Continue());
        }
    }
}
