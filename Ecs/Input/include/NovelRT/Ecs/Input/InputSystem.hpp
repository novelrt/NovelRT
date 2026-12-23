#pragma once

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
        NovelRT::Logging::LoggingService _logger;
        std::shared_ptr<NovelRT::Input::InputProvider<TInputBackend>> _inputProvider;
        std::shared_ptr<NovelRT::Windowing::WindowProvider<TWindowingBackend>> _windowProvider;
        std::map<std::string, EntityHandle> _inputMap;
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

        void Update(Timing::Timestamp /* now */, Timing::Timestamp::duration delta, NovelRT::Ecs::Catalogue catalogue) final
        {
            if(!_isInitialised)
            {
                _isInitialised = true;

                AddDefaultKBMMapping(catalogue);
                return;
            }

            _inputProvider->Update(delta);

            auto inputs = catalogue.GetComponentView<NovelRT::Ecs::Input::Components::InputEventComponent>();
            auto mouse = _inputProvider->GetMousePosition();
            for (auto&& input : _inputMap)
            {
                NovelRT::Ecs::Input::Components::InputEventComponent in;
                auto state = _inputProvider->GetKeyState(input.first);
                if (inputs.TryGetComponent(input.second, in))
                {
                    switch (state)
                    {
                        case NovelRT::Input::KeyState::KeyUp:
                        case NovelRT::Input::KeyState::KeyDown:
                        case NovelRT::Input::KeyState::KeyDownHeld:
                        {

                            auto event = InputEventComponent{in.actionHandle, state, mouse.x, mouse.y};
                            inputs.PushComponentUpdateInstruction(in.actionHandle, event);
                            break;
                        }
                        case NovelRT::Input::KeyState::Idle:
                        default:
                        {
                            inputs.RemoveComponent(input.second);
                            break;
                        }
                    }
                }
                else
                {
                    if (state != NovelRT::Input::KeyState::Idle)
                    {
                        in = InputEventComponent{input.second, state, mouse.x, mouse.y};
                        inputs.AddComponent(input.second, in);
                    }
                }
            }
        }

        void AddMapping(std::string name, std::string id, NovelRT::Ecs::Catalogue catalogue)
        {
            unused(_inputProvider->AddInputAction(name, id));
            auto handle = catalogue.CreateEntity();
            _inputMap.insert(std::pair<std::string, NovelRT::Atom>(name, handle));
            _logger.logDebug("Input Mapped: \"{}\" to {}", name, id);
        }

        void AddDefaultKBMMapping(NovelRT::Ecs::Catalogue catalogue)
        {
            AddMapping("Up", "W", catalogue);
            AddMapping("Down", "S", catalogue);
            AddMapping("Left", "A", catalogue);
            AddMapping("Right", "D", catalogue);
            AddMapping("LeftClick", "LeftMouseButton", catalogue);
            AddMapping("A", "K", catalogue);
            AddMapping("B", "L", catalogue);
            AddMapping("Enter", "Enter", catalogue);
            AddMapping("Escape", "Escape", catalogue);
        }

        [[nodiscard]] NovelRT::Ecs::EntityHandle GetMappingHandle(const std::string& mappingName) const
        {
            return _inputMap.at(mappingName);
        }
    };
}
