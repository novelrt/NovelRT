// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/Cues/ExitCue.hpp>

#include "../Bindings.hpp"

static std::string GetSpeakerName(lua_State* L, int arg)
{
    std::optional<SpeakerInfo*> speaker = std::nullopt;

    lua_pushliteral(L, "speaker");
    if (lua_rawget(L, arg) == LUA_TUSERDATA)
    {
        speaker = GetSpeaker(L, -1);
    }

    if (speaker == std::nullopt)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "speaker", "Speaker");
    }

    lua_pop(L, 1);
    return speaker.value()->Name;
}

int CreateExitCue(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TTABLE);

    auto speakerName = GetSpeakerName(L, 1);

    return CreateCue(L, std::make_unique<NovelRT::Scripting::Cues::ExitCue>(speakerName));
}
