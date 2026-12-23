// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/Cues/StopAnimationCue.hpp>

#include "../Bindings.hpp"

#include <memory>
#include <tuple>

using namespace NovelRT::Scripting::Cues;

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

static std::optional<std::string> GetKey(lua_State* L, int arg)
{
    std::optional<std::string> result = std::nullopt;

    lua_pushliteral(L, "key");
    int type = lua_rawget(L, arg);
    if (type == LUA_TSTRING)
    {
        size_t length = 0;
        const char* it = lua_tolstring(L, -1, &length);
        result = std::string(it, length);
    }
    else if (type != LUA_TNIL && type != LUA_TNONE)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "key", lua_typename(L, LUA_TSTRING));
    }

    lua_pop(L, 1);
    return result;
}

int CreateStopAnimationCue(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TTABLE);

    auto speakerName = GetSpeakerName(L, 1);
    auto key = GetKey(L, 1);

    return CreateCue(L, std::make_unique<StopAnimationCue>(speakerName, key));
}
