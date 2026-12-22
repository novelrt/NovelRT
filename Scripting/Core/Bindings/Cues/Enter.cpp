// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/Cues/EnterCue.hpp>

#include "../Bindings.hpp"

static SpeakerInfo* GetSpeakerObj(lua_State* L, int arg)
{
    SpeakerInfo* speaker = nullptr;

    lua_pushliteral(L, "speaker");
    if (lua_rawget(L, arg) == LUA_TUSERDATA)
    {
        speaker = GetSpeaker(L, -1);
    }

    if (speaker == nullptr)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "speaker", "Speaker");
    }

    lua_pop(L, 1);
    return speaker;
}

static std::pair<const std::string, PoseInfo>* GetPose(lua_State* L, SpeakerInfo* speaker, int arg)
{
    std::pair<const std::string, PoseInfo>* pose = nullptr;

    lua_pushliteral(L, "pose");
    if (lua_rawget(L, arg) == LUA_TSTRING)
    {
        std::size_t poseLength;
        const char* poseName = luaL_tolstring(L, -1, &poseLength);
        lua_pop(L, 1);

        auto it = speaker->Poses.find(std::string(poseName, poseLength));
        if (it != speaker->Poses.end())
            pose = &*it;
    }

    if (pose == nullptr)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "pose", lua_typename(L, LUA_TSTRING));
    }

    lua_pop(L, 1);
    return pose;
}

static NovelRT::Maths::GeoVector2F ReadVector2(lua_State* L, const char* field, int arg)
{
    auto length = lua_rawlen(L, -1);
    if (length != 2)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), field, lua_typename(L, LUA_TTABLE));
    }

    if (lua_rawgeti(L, -1, 1) != LUA_TNUMBER)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), lua_pushfstring(L, "%s[1]", field), lua_typename(L, LUA_TNUMBER));
    }

    double x = lua_tonumber(L, -1);
    lua_pop(L, 1);

    if (lua_rawgeti(L, -1, 2) != LUA_TNUMBER)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), lua_pushfstring(L, "%s[2]", field), lua_typename(L, LUA_TNUMBER));
    }

    double y = lua_tonumber(L, -1);
    lua_pop(L, 1);

    return {float(x), float(y)};
}

static NovelRT::Maths::GeoVector2F GetPosition(lua_State* L, int arg)
{
    NovelRT::Maths::GeoVector2F position{0, 0};

    lua_pushliteral(L, "position");
    int type = lua_rawget(L, arg);
    if (type == LUA_TTABLE)
    {
        position = ReadVector2(L, "position", arg);
    }
    else if (type == LUA_TNIL || type == LUA_TNONE)
    {
        position = {0, 0};
    }
    else
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "position", lua_typename(L, LUA_TTABLE));
    }

    lua_pop(L, 1);
    return position;
}

static NovelRT::Maths::GeoVector2F GetScale(lua_State* L, int arg)
{
    NovelRT::Maths::GeoVector2F scale{0, 0};

    lua_pushliteral(L, "scale");
    int type = lua_rawget(L, arg);
    if (type == LUA_TTABLE)
    {
        scale = ReadVector2(L, "scale", arg);
    }
    else if (type == LUA_TNIL || type == LUA_TNONE)
    {
        scale = {0, 0};
    }
    else
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "scale", lua_typename(L, LUA_TTABLE));
    }

    lua_pop(L, 1);
    return scale;
}

static double GetRotation(lua_State* L, int arg)
{
    double rotation = 0.0;

    lua_pushliteral(L, "rotation");
    int type = lua_rawget(L, arg);
    if (type == LUA_TNUMBER)
    {
        rotation = lua_tonumber(L, -1);
    }
    else if (type == LUA_TNIL || type == LUA_TNONE)
    {
        rotation = 0.0;
    }
    else
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "rotation", lua_typename(L, LUA_TNUMBER));
    }

    lua_pop(L, 1);
    return rotation;
}

int CreateEnterCue(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TTABLE);

    auto speaker = GetSpeakerObj(L, 1);
    auto pose = GetPose(L, speaker, 1);
    auto position = GetPosition(L, 1);
    auto scale = GetScale(L, 1);
    auto rotation = GetRotation(L, 1);

    return CreateCue(L, std::make_unique<NovelRT::Scripting::Cues::EnterCue>(speaker->Name,
                                                                             NovelRT::Scripting::Cues::EnterCue::Pose
                                                                             {
                                                                                 .Name = pose->first,
                                                                                 .Sprite = pose->second.Sprite
                                                                             },
                                                                             position,
                                                                             scale,
                                                                             rotation));
}
