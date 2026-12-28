#pragma once

#include <NovelRT/Ecs/Input/Components/InputMappingComponent.hpp>
#include <NovelRT/Input/KeyState.hpp>
#include <NovelRT/Input/NovelKey.hpp>
#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentView.hpp>
#include <NovelRT/Ecs/Components/TransformComponent.hpp>
#include <NovelRT/Ecs/EntityGraphView.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/IEcsSystem.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>

#include <NovelRT/Ecs/Input/Components/InputEventComponent.hpp>

#include <NovelRT/Input/InputProvider.hpp>

#include <NovelRT/Logging/BuiltInLogSections.hpp>
#include <NovelRT/Logging/LoggingService.hpp>

#include <NovelRT/Windowing/WindowProvider.hpp>

#include <map>

using namespace NovelRT::Ecs::Input::Components;

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

namespace NovelRT::Ecs::Input
{
    template<typename TInputBackend, typename TWindowingBackend>
    class InputSystem : public NovelRT::Ecs::IEcsSystem
    {
    private:
        struct ActionRecord
        {
            NovelRT::Ecs::EntityHandle handle;
            Components::InputMappingComponent mapping;
        };

        NovelRT::Logging::LoggingService _logger;
        std::shared_ptr<NovelRT::Input::InputProvider<TInputBackend>> _inputProvider;
        std::shared_ptr<NovelRT::Windowing::WindowProvider<TWindowingBackend>> _windowProvider;
        std::unordered_map<std::string, ActionRecord> _actions;
        bool _isInitialised = false;

    public:
        InputSystem(std::shared_ptr<NovelRT::Input::InputProvider<TInputBackend>> inputProvider,
                    std::shared_ptr<NovelRT::Windowing::WindowProvider<TWindowingBackend>> windowingProvider)
            : _logger(NovelRT::Logging::CONSOLE_LOG_INPUT),
              _inputProvider(std::move(inputProvider)),
              _windowProvider(std::move(windowingProvider))
        {
        }

        ~InputSystem() = default;

        void Update(Timing::Timestamp /* now */,
                    Timing::Timestamp::duration delta,
                    NovelRT::Ecs::Catalogue catalogue) final
        {
            if (!_isInitialised)
            {
                _isInitialised = true;

                AddDefaultKBMMapping(catalogue);
                return;
            }

            _inputProvider->Update(delta);

            auto mouse = _inputProvider->GetMousePosition();
            auto events = catalogue.GetComponentView<NovelRT::Ecs::Input::Components::InputEventComponent>();

            for (auto&& [name, record] : _actions)
            {
                auto state = _inputProvider->GetKeyState(name);

                NovelRT::Ecs::Input::Components::InputEventComponent existingEvent{};
                bool hasExisting = events.TryGetComponent(record.handle, existingEvent);
                NovelRT::Input::KeyState previousState =
                    hasExisting ? existingEvent.state : NovelRT::Input::KeyState::Idle;
                NovelRT::Ecs::Input::Components::InputEventComponent event{record.handle, state, previousState, mouse.x,
                                                                           mouse.y};

                bool changed =
                    !hasExisting || existingEvent.state != event.state ||
                    existingEvent.previousState != event.previousState ||
                    (state != NovelRT::Input::KeyState::Idle && (existingEvent.mousePositionX != event.mousePositionX ||
                                                                 existingEvent.mousePositionY != event.mousePositionY));

                if (changed)
                {
                    events.PushComponentAssignmentInstruction(record.handle, event);
                }
            }
        }

        void AddMapping(std::string name, std::string key, NovelRT::Ecs::Catalogue catalogue)
        {
            auto mappings = catalogue.GetComponentView<Components::InputMappingComponent>();
            auto existing = _actions.find(name);

            if (existing != _actions.end())
            {
                auto& record = existing->second;
                if (record.mapping.HasBinding(key))
                {
                    return;
                }

                if (!record.mapping.AppendBinding(key))
                {
                    throw Exceptions::InvalidOperationException("Cannot add input binding: action \"" + name +
                                                                "\" has reached its binding limit or key "
                                                                "identifier \"" +
                                                                key + "\" is too long.");
                }

                unused(_inputProvider->AddInputAction(name, key));
                mappings.PushComponentAssignmentInstruction(record.handle, record.mapping);
                _logger.logDebug("Input Binding Added: \"{}\" -> {}", name, key);
                return;
            }

            Components::InputMappingComponent mapping{};
            if (!mapping.SetActionName(name) || !mapping.AppendBinding(key))
            {
                throw Exceptions::InvalidOperationException("Cannot add input mapping: action name \"" + name +
                                                            "\" or key identifier \"" + key +
                                                            "\" exceeds the component limits.");
            }

            unused(_inputProvider->AddInputAction(name, key));
            auto handle = catalogue.CreateEntity();
            mappings.PushComponentAssignmentInstruction(handle, mapping);
            _actions.emplace(name, ActionRecord{handle, mapping});
            _logger.logDebug("Input Mapped: \"{}\" to {}", name, key);
        }

        void AddDefaultKBMMapping(NovelRT::Ecs::Catalogue catalogue)
        {
            AddMapping("Up", "W", catalogue);
            AddMapping("Down", "S", catalogue);
            AddMapping("Left", "A", catalogue);
            AddMapping("Right", "D", catalogue);
            AddMapping("MenuUp", "Up", catalogue);
            AddMapping("MenuDown", "Down", catalogue);
            AddMapping("MenuLeft", "Left", catalogue);
            AddMapping("MenuRight", "Right", catalogue);
            AddMapping("LeftClick", "LeftMouseButton", catalogue);
            AddMapping("A", "K", catalogue);
            AddMapping("B", "L", catalogue);
            AddMapping("Enter", "Enter", catalogue);
            AddMapping("Escape", "Escape", catalogue);
        }

        [[nodiscard]] NovelRT::Ecs::EntityHandle GetMappingHandle(const std::string& mappingName) const
        {
            return _actions.at(mappingName).handle;
        }
    };
}
