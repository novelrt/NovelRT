// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include "NovelRT/Graphics/RGBAColour.hpp"
#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentView.hpp>
#include <NovelRT/Ecs/EntityGraphView.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>

#include <NovelRT/Input/KeyState.hpp>

#include <NovelRT/Ecs/Components/EntityGraphComponent.hpp>
#include <NovelRT/Ecs/Components/TransformComponent.hpp>
#include <NovelRT/Ecs/Input/Components/InputEventComponent.hpp>
#include <NovelRT/Ecs/Input/Components/InputMappingComponent.hpp>
#include <NovelRT/Ecs/Scripting/Components/ActiveDecisionTree.hpp>
#include <NovelRT/Ecs/Scripting/Components/Branch.hpp>
#include <NovelRT/Ecs/Scripting/Components/BranchChoice.hpp>
#include <NovelRT/Ecs/Scripting/Components/ContinueDecisionTree.hpp>
#include <NovelRT/Ecs/UI/Components/UIButton.hpp>
#include <NovelRT/Ecs/UI/Components/UIClickEvent.hpp>
#include <NovelRT/Ecs/UI/Components/UIElement.hpp>
#include <NovelRT/Ecs/UI/Components/UIText.hpp>
#include <NovelRT/Ecs/UI/Components/UIWidgetContainer.hpp>

#include <NovelRT/Ecs/Scripting/UI/BranchTranslationSystem.hpp>

void NovelRT::Ecs::Scripting::UI::BranchTranslationSystem::CleanupInactiveTrees(Catalogue& catalogue)
{
    auto trees = catalogue.GetComponentView<Components::ActiveDecisionTree>();

    for (auto it = _activeTrees.begin(), end = _activeTrees.end(); it != end;)
    {
        if (trees.HasComponent(it->first))
        {
            ++it;
            continue;
        }

        catalogue.DeleteEntity(it->second.messageContainer);
        catalogue.DeleteEntity(it->second.message);
        catalogue.DeleteEntity(it->second.choiceContainer);
        for (const auto& id : it->second.choices)
        {
            catalogue.DeleteEntity(id);
        }

        it = _activeTrees.erase(it);
    }
}

void NovelRT::Ecs::Scripting::UI::BranchTranslationSystem::IdentifyNewTrees(Catalogue& catalogue)
{
    auto [trees, transforms, uiButtons] =
        catalogue
            .GetComponentViews<NovelRT::Ecs::Scripting::Components::ActiveDecisionTree,
                               NovelRT::Ecs::Components::TransformComponent, NovelRT::Ecs::UI::Components::UIButton>();

    for (auto [entity, _] : trees)
    {
        auto it = _activeTrees.find(entity);
        if (it != _activeTrees.end())
        {
            continue;
        }

        it = _activeTrees.emplace_hint(it, entity,
                                       TreeInfo{.messageContainer = catalogue.CreateEntity(),
                                                .message = catalogue.CreateEntity(),
                                                .choiceContainer = catalogue.CreateEntity(),
                                                .choices = {}});

        // TODO: this should be set elsewhere
        transforms.PushComponentUpdateInstruction(
            it->second.messageContainer, NovelRT::Ecs::Components::TransformComponent{.position = {320.0f, 860.0f},
                                                                                      .scale = {1280.0f, 200.0f},
                                                                                      .rotationInRadians = 0.0f});

        transforms.PushComponentUpdateInstruction(
            it->second.choiceContainer, NovelRT::Ecs::Components::TransformComponent{.position = {320.0f, 20.0f},
                                                                                     .scale = {1280.0f, 820.0f},
                                                                                     .rotationInRadians = 0.0f});

        NovelRT::Ecs::EntityGraphView messageRelations{catalogue, it->second.messageContainer,
                                                       NovelRT::Ecs::Components::EntityGraphComponent{}};
        messageRelations.AddInsertChildInstruction(it->second.message);
        messageRelations.Commit();
    }
}

void NovelRT::Ecs::Scripting::UI::BranchTranslationSystem::UpdateContainers(Catalogue& catalogue)
{
    auto [branches, branchChoices, continues, graphComponents, transforms, uiButtons, uiClickEvents, uiElements,
          uiTexts, uiWidgetContainers, inputEvents, inputMappings] =
        catalogue
            .GetComponentViews<Components::Branch, Components::BranchChoice, Components::ContinueDecisionTree,
                               NovelRT::Ecs::Components::EntityGraphComponent,
                               NovelRT::Ecs::Components::TransformComponent, NovelRT::Ecs::UI::Components::UIButton,
                               NovelRT::Ecs::UI::Components::UIClickEvent, NovelRT::Ecs::UI::Components::UIElement,
                               NovelRT::Ecs::UI::Components::UIText, NovelRT::Ecs::UI::Components::UIWidgetContainer,
                               NovelRT::Ecs::Input::Components::InputEventComponent, 
                               NovelRT::Ecs::Input::Components::InputMappingComponent>();

    if (!_confirmActionHandle.has_value() || !_upActionHandle.has_value() || !_downActionHandle.has_value())
    {
        for (auto [entity, mapping] : inputMappings)
        {
            auto name = mapping.GetActionName();
            if (name == _confirmActionName)
            {
                _confirmActionHandle = entity;
            }
            if (name == _upActionName)
            {
                _upActionHandle = entity;
            }
            if (name == _downActionName)
            {
                _downActionHandle = entity;
            }
        }
    }

    auto isPressed = [&](const std::optional<EntityHandle>& handle)
    {
        if (!handle.has_value())
        {
            return false;
        }

        NovelRT::Ecs::Input::Components::InputEventComponent input{};
        return inputEvents.TryGetComponent(*handle, input) &&
            input.WasPressedThisFrame();
    };

    bool upPressed = isPressed(_upActionHandle);
    bool downPressed = isPressed(_downActionHandle);
    bool confirmPressed = isPressed(_confirmActionHandle);

    for (auto& [entity, info] : _activeTrees)
    {
        if (branches.HasComponent(entity))
        {
            auto branch = branches.GetComponent(entity);
            std::string prompt = *branch.prompt;
            if (prompt != info.lastPrompt)
            {
                info.lastPrompt = prompt;
                info.selectedIndex.reset();
            }

            size_t choiceCount = branch.choices->size();

            if (info.selectedIndex.has_value() && (*info.selectedIndex >= choiceCount))
            {
                info.selectedIndex.reset();
            }

            if(choiceCount == 0)
            {
                info.selectedIndex = 0;
            }
            else if(info.selectedIndex >= choiceCount)
            {
                info.selectedIndex = choiceCount - 1;
            }

            if(choiceCount > 0)
            {
                if (downPressed)
                {
                    info.selectedIndex = info.selectedIndex.has_value() ? 
                        ((*info.selectedIndex + 1) % choiceCount) : 0;
                }
                if (upPressed)
                {
                    info.selectedIndex = info.selectedIndex.has_value() ?
                        ((*info.selectedIndex + choiceCount - 1) % choiceCount) : (choiceCount - 1);
                }
            }

            uiElements.PushComponentUpdateInstruction(
                info.messageContainer,
                NovelRT::Ecs::UI::Components::UIElement{.Type = NovelRT::Ecs::UI::UIComponentType::Container});

            uiElements.PushComponentUpdateInstruction(
                info.message, NovelRT::Ecs::UI::Components::UIElement{.Type = NovelRT::Ecs::UI::UIComponentType::Text});

            uiElements.PushComponentUpdateInstruction(
                info.choiceContainer,
                NovelRT::Ecs::UI::Components::UIElement{.Type = NovelRT::Ecs::UI::UIComponentType::Container});

            uiWidgetContainers.PushComponentUpdateInstruction(
                info.choiceContainer,
                NovelRT::Ecs::UI::Components::UIWidgetContainer{.title = new std::string("Choices")});

            uiWidgetContainers.PushComponentUpdateInstruction(
                info.messageContainer,
                NovelRT::Ecs::UI::Components::UIWidgetContainer{.title = new std::string("Prompt")});

            uiTexts.PushComponentUpdateInstruction(
                info.message, NovelRT::Ecs::UI::Components::UIText{.textValue = new std::string(prompt),
                                                                   .colour = {255, 255, 255, 255}});

            NovelRT::Ecs::EntityGraphView choiceRelations =
                graphComponents.HasComponent(info.choiceContainer)
                    ? NovelRT::Ecs::EntityGraphView{catalogue, info.choiceContainer,
                                                    graphComponents.GetComponent(info.choiceContainer)}
                    : NovelRT::Ecs::EntityGraphView{catalogue, info.choiceContainer,
                                                    NovelRT::Ecs::Components::EntityGraphComponent{}};

            if (info.choices.size() > branch.choices->size())
            {
                for (size_t i = branch.choices->size(); i < info.choices.size(); i++)
                {
                    choiceRelations.AddRemoveChildInstruction(info.choices[i]);
                    catalogue.DeleteEntity(info.choices[i]);
                }

                info.choices.resize(branch.choices->size());
            }

            for (size_t i = 0; i < info.choices.size(); i++)
            {
                bool selected = info.selectedIndex.has_value() && (i == info.selectedIndex);
                uiElements.PushComponentUpdateInstruction(
                    info.choices[i],
                    NovelRT::Ecs::UI::Components::UIElement{.Type = NovelRT::Ecs::UI::UIComponentType::Button});

                uiButtons.PushComponentUpdateInstruction(info.choices[i],
                                                         NovelRT::Ecs::UI::Components::UIButton{
                                                             .label = new std::string(branch.choices->at(i)),
                                                             .eventId = i,
                                                             .bgColour = selected ? 
                                                                NovelRT::Graphics::RGBAColour{0,119,255,255} : 
                                                                NovelRT::Graphics::RGBAColour{0, 102, 204, 255},
                                                             .activeColour = {0, 82, 163, 255},
                                                             .hoveredColour = {0, 119, 255, 255},
                                                             .textColour = {255, 255, 255, 255},
                                                         });

                // choiceRelations.AddInsertChildInstruction(info.choices[i]);
            }

            for (size_t i = info.choices.size(); i < branch.choices->size(); i++)
            {
                auto button = catalogue.CreateEntity();
                info.choices.push_back(button);
                bool selected = info.selectedIndex.has_value() && (i == info.selectedIndex);

                uiElements.PushComponentUpdateInstruction(
                    button, NovelRT::Ecs::UI::Components::UIElement{.Type = NovelRT::Ecs::UI::UIComponentType::Button});

                std::string text = branch.choices->at(i);
                uiButtons.PushComponentUpdateInstruction(button, NovelRT::Ecs::UI::Components::UIButton{
                                                                     .label = new std::string(text),
                                                                     .eventId = i,
                                                                     .bgColour = selected ? 
                                                                        NovelRT::Graphics::RGBAColour{0,119,255,255} : 
                                                                        NovelRT::Graphics::RGBAColour{0, 102, 204, 255},
                                                                     .activeColour = {0, 82, 163, 255},
                                                                     .hoveredColour = {0, 119, 255, 255},
                                                                     .textColour = {255, 255, 255, 255},
                                                                 });

                transforms.PushComponentUpdateInstruction(
                    button, NovelRT::Ecs::Components::TransformComponent{.position = {20.0f, 20.0f + 35.0f * i},
                                                                         .scale = {1240.0f, 30.0f},
                                                                         .rotationInRadians = 0.0f});

                choiceRelations.AddInsertChildInstruction(button);
            }

            choiceRelations.Commit();
        }
        else
        {
            uiElements.RemoveComponent(info.messageContainer);
            uiElements.RemoveComponent(info.message);
            uiElements.RemoveComponent(info.choiceContainer);
            for (size_t i = 0; i < info.choices.size(); i++)
            {
                uiElements.RemoveComponent(info.choices[i]);
            }
        }

        bool continued = false;
        for (size_t i = 0; i < info.choices.size(); i++)
        {
            if (uiClickEvents.HasComponent(info.choices[i]))
            {
                uiClickEvents.RemoveComponent(info.choices[i]);

                branchChoices.PushComponentUpdateInstruction(entity, Components::BranchChoice{.choiceIndex = i});
                continues.PushComponentUpdateInstruction(entity, Components::ContinueDecisionTree{});
                continued = true;
                break;
            }
        }

        if(!continued && branches.HasComponent(entity) && confirmPressed && !continues.HasComponent(entity) &&
            info.selectedIndex.has_value() && info.selectedIndex < info.choices.size())
        {
            branchChoices.PushComponentUpdateInstruction(entity, Components::BranchChoice{.choiceIndex = info.selectedIndex.value()});
            continues.PushComponentUpdateInstruction(entity, Components::ContinueDecisionTree{});
        }
    }
}

NovelRT::Ecs::Scripting::UI::BranchTranslationSystem::BranchTranslationSystem()
{
}

void NovelRT::Ecs::Scripting::UI::BranchTranslationSystem::Update(Timing::Timestamp /* now */,
                                                                  Timing::Timestamp::duration /* delta */,
                                                                  Catalogue catalogue)
{
    CleanupInactiveTrees(catalogue);
    IdentifyNewTrees(catalogue);

    UpdateContainers(catalogue);
}
