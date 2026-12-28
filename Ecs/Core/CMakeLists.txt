include(NovelRTBuildSystem)

NovelRTBuildSystem_DeclareModule(LIBRARY NovelRT::Ecs::Core
  DEPENDS
    NovelRT::Maths
    NovelRT::Timing
    NovelRT::Utilities
    NovelRT::Logging

  SOURCES
    Catalogue.cpp
    ComponentCache.cpp
    EcsDefaultsBuilder.cpp
    EcsUtils.cpp
    EntityAllocator.cpp
    EntityCache.cpp
    EntityGraphView.cpp
    LinkedEntityListView.cpp
    SystemScheduler.cpp

  HEADERS
    include/NovelRT/Ecs/Components/EntityGraphComponent.hpp
    include/NovelRT/Ecs/Components/LinkedEntityListNodeComponent.hpp
    include/NovelRT/Ecs/Components/TransformComponent.hpp
    include/NovelRT/Ecs/Catalogue.hpp
    include/NovelRT/Ecs/CommandList.hpp
    include/NovelRT/Ecs/ComponentBuffer.hpp
    include/NovelRT/Ecs/ComponentCache.hpp
    include/NovelRT/Ecs/ComponentView.hpp
    include/NovelRT/Ecs/EcsDefaultsBuilder.hpp
    include/NovelRT/Ecs/EcsUtils.hpp
    include/NovelRT/Ecs/EntityAllocator.hpp
    include/NovelRT/Ecs/EntityHandle.hpp
    include/NovelRT/Ecs/EntityCache.hpp
    include/NovelRT/Ecs/EntityGraphView.hpp
    include/NovelRT/Ecs/ExecutionContext.hpp
    include/NovelRT/Ecs/IComponentBuffer.hpp
    include/NovelRT/Ecs/IEcsSystem.hpp
    include/NovelRT/Ecs/ImplDetail.hpp
    include/NovelRT/Ecs/LinkedEntityListView.hpp
    include/NovelRT/Ecs/MiscTemplateImpls.hpp
    include/NovelRT/Ecs/SparseSet.hpp
    include/NovelRT/Ecs/SystemScheduler.hpp
    include/NovelRT/Ecs/SystemSchedulerBuilder.hpp
)
