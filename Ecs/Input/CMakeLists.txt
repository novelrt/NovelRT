include(NovelRTBuildSystem)

NovelRTBuildSystem_DeclareModule(LIBRARY NovelRT::Ecs::Input
  DEPENDS
    NovelRT::Ecs::Core
    NovelRT::Input::Core

  SOURCES
    InputSystem.cpp

  HEADERS
    include/NovelRT/Ecs/Input/Components/InputEventComponent.hpp
    include/NovelRT/Ecs/Input/Components/InputMappingComponent.hpp
    include/NovelRT/Ecs/Input/InputSystem.hpp
    include/NovelRT/Ecs/Input/EcsInputBuilder.hpp
)
