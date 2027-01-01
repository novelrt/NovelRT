// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include "NovelRT/Graphics/RGBAColour.hpp"
#include <NovelRT/Exceptions/InvalidOperationException.hpp>

#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentView.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>

#include <NovelRT/Ecs/Animation/Tween.hpp>

#include <NovelRT/Ecs/Components/EntityGraphComponent.hpp>
#include <NovelRT/Ecs/Components/TransformComponent.hpp>
#include <NovelRT/Ecs/Graphics/Components/Sprite.hpp>
#include <NovelRT/Ecs/Scripting/Components/ActiveDecisionTree.hpp>
#include <NovelRT/Ecs/Scripting/Components/Cue.hpp>
#include <NovelRT/Ecs/Scripting/Components/SpokenLine.hpp>

#include <NovelRT/Ecs/Scripting/Graphics/ScriptingGraphicsSystem.hpp>

#include <NovelRT/Utilities/Macros.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <type_traits>
#include <variant>

namespace NovelRT::Ecs::Animation
{
    template<>
    struct DefaultTweenInterpolator<NovelRT::Graphics::RGBAColour>
    {
        using Colour = NovelRT::Graphics::RGBAColour;

        Colour operator()(const Colour& start, const Colour& target, float progress) const
        {
            const auto channel = [progress](uint8_t from, uint8_t to)
            {
                const float value =
                    static_cast<float>(from) + ((static_cast<float>(to) - static_cast<float>(from)) * progress);

                return static_cast<uint8_t>(std::lround(std::clamp(value, 0.0f, 255.0f)));
            };

            return Colour{channel(start.r, target.r), channel(start.g, target.g), channel(start.b, target.b),
                          channel(start.a, target.a)};
        }
    };
}

void NovelRT::Ecs::Scripting::Graphics::ScriptingGraphicsSystem::CleanupInactiveTrees(Catalogue& catalogue)
{
    auto trees = catalogue.GetComponentView<Components::ActiveDecisionTree>();

    for (auto it = _activeTrees.begin(), end = _activeTrees.end(); it != end;)
    {
        if (trees.HasComponent(it->first))
        {
            ++it;
            continue;
        }

        for (const auto& [_, character] : it->second.knownCharacters)
        {
            catalogue.DeleteEntity(character.sprite);
        }

        it = _activeTrees.erase(it);
    }
}

void NovelRT::Ecs::Scripting::Graphics::ScriptingGraphicsSystem::IdentifyNewTrees(Catalogue& catalogue)
{
    auto trees = catalogue.GetComponentView<Components::ActiveDecisionTree>();

    for (auto [entity, _] : trees)
    {
        auto it = _activeTrees.find(entity);
        if (it != _activeTrees.end())
        {
            continue;
        }

        _activeTrees.emplace_hint(it, entity, TreeInfo{});
    }
}

void NovelRT::Ecs::Scripting::Graphics::ScriptingGraphicsSystem::UpdateCharacterInformation(Catalogue& catalogue)
{
    constexpr auto getOrCreateCharacter = [](Catalogue& catalogue, TreeInfo& info, std::string speaker)
    {
        auto characterIt = info.knownCharacters.find(speaker);
        if (characterIt == info.knownCharacters.end())
        {
            CharacterInfo characterInfo{
                .knownPoses = {}, .runningAnimations = {}, .activePose = {}, .sprite = catalogue.CreateEntity()};
            characterIt = info.knownCharacters.emplace_hint(characterIt, speaker, characterInfo);
        }

        return characterIt;
    };

    auto updatePoses = [this, getOrCreateCharacter](Catalogue& catalogue, TreeInfo& info, auto* cue)
    {
        auto characterIt = getOrCreateCharacter(catalogue, info, cue->Speaker);

        auto& characterInfo = characterIt->second;
        auto poseIt = characterInfo.knownPoses.find(cue->Pose);
        if (poseIt == characterInfo.knownPoses.end())
        {
            auto sprite = _resourceLoader->TryGetAssetIdBasedOnFilePath(cue->Sprite);
            if (!sprite.has_value())
            {
                return;
            }

            poseIt = characterInfo.knownPoses.emplace_hint(poseIt, cue->Pose, sprite.value());
        }

        characterInfo.activePose = poseIt->second;
    };

    auto queueAnimation =
        [getOrCreateCharacter](Catalogue& catalogue, TreeInfo& info, Components::AnimateCue* animation)
    {
        constexpr auto getTweenMethod =
            []<auto Member>(NovelRT::Scripting::Cues::ValueKind kind, NovelRT::Scripting::Cues::Easing easing)
        {
            switch (kind)
            {
                case NovelRT::Scripting::Cues::ValueKind::Target:
                    switch (easing)
                    {
                        case NovelRT::Scripting::Cues::Easing::Linear:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::Linear>::ToTarget;
                        case NovelRT::Scripting::Cues::Easing::InQuadratic:
                            return NovelRT::Ecs::Animation::Tween<
                                Member, NovelRT::Ecs::Animation::Easing::InQuadratic>::ToTarget;
                        case NovelRT::Scripting::Cues::Easing::OutQuadratic:
                            return NovelRT::Ecs::Animation::Tween<
                                Member, NovelRT::Ecs::Animation::Easing::OutQuadratic>::ToTarget;
                        case NovelRT::Scripting::Cues::Easing::InOutQuadratic:
                            return NovelRT::Ecs::Animation::Tween<
                                Member, NovelRT::Ecs::Animation::Easing::InOutQuadratic>::ToTarget;
                        case NovelRT::Scripting::Cues::Easing::InCubic:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::InCubic>::ToTarget;
                        case NovelRT::Scripting::Cues::Easing::OutCubic:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::OutCubic>::ToTarget;
                        case NovelRT::Scripting::Cues::Easing::InOutCubic:
                            return NovelRT::Ecs::Animation::Tween<
                                Member, NovelRT::Ecs::Animation::Easing::InOutCubic>::ToTarget;
                        case NovelRT::Scripting::Cues::Easing::InSine:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::InSine>::ToTarget;
                        case NovelRT::Scripting::Cues::Easing::OutSine:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::OutSine>::ToTarget;
                        case NovelRT::Scripting::Cues::Easing::InOutSine:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::InOutSine>::ToTarget;

                        default:
                            throw NovelRT::Exceptions::InvalidOperationException("Unknown easing");
                    }
                    break;
                case NovelRT::Scripting::Cues::ValueKind::Offset:
                    switch (easing)
                    {
                        case NovelRT::Scripting::Cues::Easing::Linear:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::Linear>::ByOffset;
                        case NovelRT::Scripting::Cues::Easing::InQuadratic:
                            return NovelRT::Ecs::Animation::Tween<
                                Member, NovelRT::Ecs::Animation::Easing::InQuadratic>::ByOffset;
                        case NovelRT::Scripting::Cues::Easing::OutQuadratic:
                            return NovelRT::Ecs::Animation::Tween<
                                Member, NovelRT::Ecs::Animation::Easing::OutQuadratic>::ByOffset;
                        case NovelRT::Scripting::Cues::Easing::InOutQuadratic:
                            return NovelRT::Ecs::Animation::Tween<
                                Member, NovelRT::Ecs::Animation::Easing::InOutQuadratic>::ByOffset;
                        case NovelRT::Scripting::Cues::Easing::InCubic:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::InCubic>::ByOffset;
                        case NovelRT::Scripting::Cues::Easing::OutCubic:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::OutCubic>::ByOffset;
                        case NovelRT::Scripting::Cues::Easing::InOutCubic:
                            return NovelRT::Ecs::Animation::Tween<
                                Member, NovelRT::Ecs::Animation::Easing::InOutCubic>::ByOffset;
                        case NovelRT::Scripting::Cues::Easing::InSine:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::InSine>::ByOffset;
                        case NovelRT::Scripting::Cues::Easing::OutSine:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::OutSine>::ByOffset;
                        case NovelRT::Scripting::Cues::Easing::InOutSine:
                            return NovelRT::Ecs::Animation::Tween<Member,
                                                                  NovelRT::Ecs::Animation::Easing::InOutSine>::ByOffset;

                        default:
                            throw NovelRT::Exceptions::InvalidOperationException("Unknown easing");
                    }
                    break;
                default:
                    throw NovelRT::Exceptions::InvalidOperationException("Unknown value kind");
            }
        };

        constexpr auto getTweenOptions = [](NovelRT::Scripting::Cues::AnimationKind kind)
        {
            switch (kind)
            {
                case NovelRT::Scripting::Cues::AnimationKind::OneShot:
                    return NovelRT::Ecs::Animation::TweenOptions{.repetition = NovelRT::Ecs::Animation::TweenCycles{1},
                                                                 .loopMode =
                                                                     NovelRT::Ecs::Animation::TweenLoopMode::Repeat};
                case NovelRT::Scripting::Cues::AnimationKind::Repeating:
                    return NovelRT::Ecs::Animation::TweenOptions{.repetition = NovelRT::Ecs::Animation::TweenForever{},
                                                                 .loopMode =
                                                                     NovelRT::Ecs::Animation::TweenLoopMode::Repeat};
                case NovelRT::Scripting::Cues::AnimationKind::Looping:
                    return NovelRT::Ecs::Animation::TweenOptions{.repetition = NovelRT::Ecs::Animation::TweenForever{},
                                                                 .loopMode =
                                                                     NovelRT::Ecs::Animation::TweenLoopMode::PingPong};
                default:
                    throw NovelRT::Exceptions::InvalidOperationException("Unknown animation kind");
            }
        };

        auto characterIt = getOrCreateCharacter(catalogue, info, animation->Speaker);
        auto& characterInfo = characterIt->second;
        auto systemId = std::visit(
            [&characterInfo, &animation, &catalogue, getTweenMethod, getTweenOptions](auto&& arg)
            {
                auto options = getTweenOptions(animation->AnimationKind);
                auto duration = std::chrono::duration_cast<NovelRT::Timing::GameClock::duration>(
                    std::chrono::duration<double>(animation->DurationSeconds));

                using T = std::decay_t<decltype(arg)>;
                if constexpr (std::is_same_v<T, Components::AnimateSpritePositionCue>)
                {
                    return (getTweenMethod.template operator()<&NovelRT::Ecs::Components::TransformComponent::position>(
                        animation->ValueKind, animation->Easing))(catalogue, characterInfo.sprite, arg.TargetOrOffset,
                                                                  duration, options, {});
                }
                else if constexpr (std::is_same_v<T, Components::AnimateSpriteScaleCue>)
                {
                    return (getTweenMethod.template operator()<&NovelRT::Ecs::Components::TransformComponent::scale>(
                        animation->ValueKind, animation->Easing))(catalogue, characterInfo.sprite, arg.TargetOrOffset,
                                                                  duration, options, {});
                }
                else if constexpr (std::is_same_v<T, Components::AnimateSpriteRotationCue>)
                {
                    return (getTweenMethod
                                .template operator()<&NovelRT::Ecs::Components::TransformComponent::rotationInRadians>(
                                    animation->ValueKind, animation->Easing))(
                        catalogue, characterInfo.sprite, (float)arg.TargetOrOffset, duration, options, {});
                }
                else if constexpr (std::is_same_v<T, Components::AnimateSpriteTintCue>)
                {
                    auto colour = NovelRT::Graphics::RGBAColour::FromScalar(arg.TargetOrOffset);
                    return (getTweenMethod.template operator()<&NovelRT::Ecs::Graphics::Components::Sprite::tint>(
                        animation->ValueKind, animation->Easing))(catalogue, characterInfo.sprite, colour, duration,
                                                                  options, {});
                }
                else
                {
                    static_assert(false, "Unhandled type!");
                }
            },
            animation->Target);

        characterInfo.runningAnimations.emplace_back(animation->Key, systemId);
    };

    auto stopAnimation = [getOrCreateCharacter](Catalogue& catalogue, TreeInfo& info, Components::StopAnimateCue* cue)
    {
        auto characterIt = getOrCreateCharacter(catalogue, info, cue->Speaker);
        auto& characterInfo = characterIt->second;

        if (cue->Key == std::nullopt)
        {
            for (const auto& [_, system] : characterInfo.runningAnimations)
            {
                catalogue.CancelSystemJob(system);
            }

            characterInfo.runningAnimations.clear();
            return;
        }

        auto animationIt = std::find_if(characterInfo.runningAnimations.begin(), characterInfo.runningAnimations.end(),
                                        [&targetKey = cue->Key](const auto& tuple)
                                        {
                                            auto [key, _] = tuple;

                                            return key == targetKey;
                                        });

        if (animationIt == characterInfo.runningAnimations.end())
        {
            throw NovelRT::Exceptions::InvalidOperationException("Unknown animation with key '" + cue->Key.value() +
                                                                 "'");
        }

        auto [_, system] = *animationIt;
        catalogue.CancelSystemJob(system);
        characterInfo.runningAnimations.erase(animationIt);
    };

    auto [cueCollections, transforms] =
        catalogue.GetComponentViews<Components::CueCollection, NovelRT::Ecs::Components::TransformComponent>();

    for (auto& [entity, info] : _activeTrees)
    {
        if (!cueCollections.HasComponent(entity))
        {
            continue;
        }

        auto cueCollection = cueCollections.GetComponent(entity);
        std::vector<Components::Cue>& cues = *cueCollection.cues;
        for (auto it = cues.begin(); it != cues.end();)
        {
            if (Components::AnimateCue* animate = std::get_if<Components::AnimateCue>(&*it))
            {
                queueAnimation(catalogue, info, animate);
                it = cues.erase(it);
                continue;
            }
            else if (Components::EnterSpeakerCue* enterSpeaker = std::get_if<Components::EnterSpeakerCue>(&*it))
            {
                auto characterIt = getOrCreateCharacter(catalogue, info, enterSpeaker->Speaker);
                auto& characterInfo = characterIt->second;

                updatePoses(catalogue, info, enterSpeaker);
                transforms.AddComponent(characterInfo.sprite,
                                        NovelRT::Ecs::Components::TransformComponent{
                                            .position = enterSpeaker->Position,
                                            .scale = enterSpeaker->Scale,
                                            .rotationInRadians = float(enterSpeaker->RotationInRadians)});

                it = cues.erase(it);
                continue;
            }
            else if (Components::ExitSpeakerCue* exitSpeaker = std::get_if<Components::ExitSpeakerCue>(&*it))
            {
                auto characterIt = getOrCreateCharacter(catalogue, info, exitSpeaker->Speaker);
                auto& characterInfo = characterIt->second;

                transforms.RemoveComponent(characterInfo.sprite);

                characterInfo.activePose = uuids::uuid{};
                it = cues.erase(it);
                continue;
            }
            else if (Components::SetPoseCue* setPose = std::get_if<Components::SetPoseCue>(&*it))
            {
                updatePoses(catalogue, info, setPose);
                it = cues.erase(it);
                continue;
            }
            else if (Components::StopAnimateCue* stopAnimate = std::get_if<Components::StopAnimateCue>(&*it))
            {
                stopAnimation(catalogue, info, stopAnimate);
                it = cues.erase(it);
                continue;
            }
            it++;
        }
    }
}

void NovelRT::Ecs::Scripting::Graphics::ScriptingGraphicsSystem::ApplySpriteUpdates(Catalogue& catalogue)
{
    auto [sprites, transforms, entityGraph] =
        catalogue
            .GetComponentViews<NovelRT::Ecs::Graphics::Components::Sprite, NovelRT::Ecs::Components::TransformComponent,
                               NovelRT::Ecs::Components::EntityGraphComponent>();

    for (const auto& [entity, info] : _activeTrees)
    {
        for (const auto& [_, character] : info.knownCharacters)
        {
            if (character.activePose.is_nil())
            {
                unused(sprites.TryRemoveComponent(character.sprite));
            }
            else
            {
                NovelRT::Ecs::Graphics::Components::Sprite spriteComp{};

                if (!sprites.TryGetComponent(character.sprite, spriteComp))
                {
                    sprites.PushComponentUpdateInstruction(
                        character.sprite, Ecs::Graphics::Components::Sprite{.assetId = character.activePose});
                }
                else
                {
                    sprites.PushComponentUpdateInstruction(
                        character.sprite,
                        Ecs::Graphics::Components::Sprite{.assetId = character.activePose,
                                                          .tint = NovelRT::Graphics::RGBAColour{0, 0, 0, 0}});
                }
            }

            if (!transforms.HasComponent(character.sprite))
            {
                transforms.PushComponentUpdateInstruction(
                    character.sprite,
                    NovelRT::Ecs::Components::TransformComponent{.position = {0, 0}, .scale = {1, 1}});
            }

            if (!entityGraph.HasComponent(character.sprite))
            {
                entityGraph.AddComponent(character.sprite);
            }
        }
    }
}

NovelRT::Ecs::Scripting::Graphics::ScriptingGraphicsSystem::ScriptingGraphicsSystem(
    const std::shared_ptr<NovelRT::ResourceManagement::ResourceLoader>& resourceLoader)
    : _resourceLoader{resourceLoader}
{
}

void NovelRT::Ecs::Scripting::Graphics::ScriptingGraphicsSystem::Update(Timing::Timestamp /* now */,
                                                                        Timing::Timestamp::duration /* delta */,
                                                                        Catalogue catalogue)
{
    CleanupInactiveTrees(catalogue);
    IdentifyNewTrees(catalogue);
    UpdateCharacterInformation(catalogue);
    ApplySpriteUpdates(catalogue);
}
