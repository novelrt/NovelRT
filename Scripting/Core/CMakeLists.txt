include(NovelRTBuildSystem)

NovelRTBuildSystem_DeclareModule(LIBRARY NovelRT::Scripting::Core
  DEPENDS
    NovelRT::Exceptions
    NovelRT::Maths
    lua::lua

  SOURCES
    Bindings/Bindings.hpp

    Bindings/Fabulist.cpp
    Bindings/Actions/Choice.cpp
    Bindings/Actions/Cue.cpp
    Bindings/Actions/Speaker.cpp
    Bindings/Cues/Animate.cpp
    Bindings/Cues/Compound.cpp
    Bindings/Cues/Enter.cpp
    Bindings/Cues/Exit.cpp
    Bindings/Cues/SetPoseCue.cpp
    Bindings/Cues/SoundEffectCue.cpp
    Bindings/Cues/StopAnimation.cpp
    Bindings/Util.cpp

    Cues/CompoundCue.cpp
    Cues/EnterCue.cpp
    Cues/ExitCue.cpp
#    Cues/PlaySoundEffectCue.cpp
    Cues/SetPoseCue.cpp
    Cues/StopAnimationCue.cpp

    Statuses/Branch.cpp
    Statuses/SpokenLine.cpp
    Statuses/TriggerCue.cpp

    DecisionTree.cpp
    DecisionTreeStatus.cpp
    ScriptManager.cpp

  HEADERS
    include/NovelRT/Scripting/Cues/AnimateCue.hpp
    include/NovelRT/Scripting/Cues/CompoundCue.hpp
    include/NovelRT/Scripting/Cues/EnterCue.hpp
    include/NovelRT/Scripting/Cues/ExitCue.hpp
#    include/NovelRT/Scripting/Cues/PlaySoundEffectCue.hpp
    include/NovelRT/Scripting/Cues/StopAnimationCue.hpp

    include/NovelRT/Scripting/Statuses/TriggerCue.hpp
    include/NovelRT/Scripting/Statuses/Branch.hpp
    include/NovelRT/Scripting/Statuses/SpokenLine.hpp

    include/NovelRT/Scripting/ScriptManager.hpp
    include/NovelRT/Scripting/DecisionTree.hpp
    include/NovelRT/Scripting/DecisionTreeCue.hpp
    include/NovelRT/Scripting/DecisionTreeStatus.hpp
)
