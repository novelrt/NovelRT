// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include "NovelRT/Ecs/Components/TransformComponent.hpp"
#include <NovelRT/Ecs/EcsDefaultsBuilder.hpp>
#include <NovelRT/Maths/GeoVector2F.hpp>
#include <NovelRT/Maths/GeoVector3F.hpp>

using namespace NovelRT::Ecs;

void EcsDefaultsBuilder::operator()(SystemScheduler& scheduler)
{
    auto& cache = scheduler.GetComponentCache();

    cache.RegisterComponentType<Components::EntityGraphComponent>("NovelRT::Ecs::EntityGraphComponent");
    cache.RegisterComponentType<Components::LinkedEntityListNodeComponent>(
        "NovelRT::Ecs::LinkedEntityListNodeComponent");
    cache.RegisterComponentType<Components::TransformComponent>("NovelRT::Ecs::TransformComponent");
}

EcsDefaultsBuilder& NovelRT::Ecs::AddDefaults(SystemSchedulerBuilder& builder)
{
    return builder.Configure(EcsDefaultsBuilder{});
}
