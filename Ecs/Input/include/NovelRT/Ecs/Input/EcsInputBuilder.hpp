#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include "NovelRT/Ecs/Input/Components/InputEventComponent.hpp"
#include "NovelRT/Ecs/Input/Components/InputMappingComponent.hpp"
#include <NovelRT/Ecs/SystemSchedulerBuilder.hpp>
#include <NovelRT/Ecs/Input/InputSystem.hpp>
#include <NovelRT/Input/InputProvider.hpp>
#include <NovelRT/Windowing/WindowProvider.hpp>
#include <NovelRT/Utilities/Macros.hpp>

namespace NovelRT::Ecs::Input
{
    template<typename TInputBackend, typename TWindowingBackend>
    class EcsInputBuilder
    {
    private:
        std::shared_ptr<NovelRT::Ecs::Input::InputSystem<TInputBackend, TWindowingBackend>> _system;
        std::shared_ptr<NovelRT::Input::InputProvider<TInputBackend>> _inputProvider;
        std::shared_ptr<NovelRT::Windowing::WindowProvider<TWindowingBackend>> _wndProvider;
        
        EcsInputBuilder()
        {};

        template<typename T1, typename T2>
        friend EcsInputBuilder<T1, T2>& AddInput(SystemSchedulerBuilder&);

    public:
        EcsInputBuilder(const EcsInputBuilder& other) = default;
        EcsInputBuilder& operator=(const EcsInputBuilder& other) = default;
        EcsInputBuilder(EcsInputBuilder&& other) = default;
        EcsInputBuilder& operator=(EcsInputBuilder&& other) = default;
        ~EcsInputBuilder() = default;

        EcsInputBuilder& WithInputSystem(
            const std::shared_ptr<NovelRT::Ecs::Input::InputSystem<TInputBackend, TWindowingBackend>>&
                system)
        {
            _system = system;
            return *this;
        }

        EcsInputBuilder& WithWindowProvider(
            const std::shared_ptr<NovelRT::Windowing::WindowProvider<TWindowingBackend>>& provider)
        {
            _wndProvider = provider;
            return *this;
        }

        EcsInputBuilder& WithInputProvider(const std::shared_ptr<NovelRT::Input::InputProvider<TInputBackend>>& provider)
        {
            _inputProvider = provider;
            return *this;
        }

        EcsInputBuilder& WithDefaultInputSystem()
        {
            return WithInputSystem(
                std::make_shared<NovelRT::Ecs::Input::InputSystem<TInputBackend, TWindowingBackend>>(
_inputProvider, _wndProvider));
        }

        void operator()(SystemScheduler& scheduler)
        {
            auto& cache = scheduler.GetComponentCache();

            cache.RegisterComponentType<NovelRT::Ecs::Input::Components::InputEventComponent>(
                                        "NovelRT::Ecs::Input::InputEventComponent");
            cache.RegisterComponentType<NovelRT::Ecs::Input::Components::InputMappingComponent>(
                                        "NovelRT::Ecs::Input::InputMappingComponent");

            unused(scheduler.RegisterSystem(_system));
        }
    };

    template<typename TInputBackend, typename TWindowingBackend>
    EcsInputBuilder<TInputBackend, TWindowingBackend>& AddInput(SystemSchedulerBuilder& builder)
    {
        return builder.Configure(EcsInputBuilder<TInputBackend, TWindowingBackend>{});
    };
}
