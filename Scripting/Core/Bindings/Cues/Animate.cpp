// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Exceptions/InvalidOperationException.hpp>

#include <NovelRT/Maths/GeoVector2F.hpp>
#include <NovelRT/Maths/GeoVector3F.hpp>
#include <NovelRT/Maths/GeoVector4F.hpp>

#include <NovelRT/Scripting/Cues/AnimateCue.hpp>

#include "../Bindings.hpp"

#include <memory>
#include <tuple>

#include <iostream>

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

static std::string GetPropertyName(lua_State* L, int arg)
{
    std::optional<std::string> result = std::nullopt;

    lua_pushliteral(L, "property");
    if (lua_rawget(L, arg) == LUA_TSTRING)
    {
        size_t length = 0;
        const char* it = lua_tolstring(L, -1, &length);
        result = std::string(it, length);
    }

    if (result == std::nullopt)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "property", lua_typename(L, LUA_TSTRING));
    }

    lua_pop(L, 1);
    return result.value();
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

template<typename TEnum>
static std::optional<TEnum> ToOption(lua_State* L,
                                     int idx,
                                     std::initializer_list<std::string> names,
                                     std::initializer_list<TEnum> values)
{
    if (!lua_isstring(L, idx))
    {
        return std::nullopt;
    }

    size_t length;
    const char* it = lua_tolstring(L, idx, &length);
    std::string given(it, length);

    int index = 0;
    for (const std::string& name : names)
    {
        int current = index++;
        if (name != given)
            continue;
        return *std::next(values.begin(), current);
    }

    return std::nullopt;
}

static std::initializer_list<std::string> EasingNames = {
    "linear",    "in_quadratic", "out_quadratic", "in_out_quadratic", "in_cubic",
    "out_cubic", "in_out_cubic", "in_sine",       "out_sine",         "in_out_sine"};
static std::initializer_list<Easing> EasingValues = {
    Easing::Linear,   Easing::InQuadratic, Easing::OutQuadratic, Easing::InOutQuadratic, Easing::InCubic,
    Easing::OutCubic, Easing::InOutCubic,  Easing::InSine,       Easing::OutSine,        Easing::InOutSine};

static Easing GetEasing(lua_State* L, int arg)
{
    std::optional<Easing> result = std::nullopt;

    lua_pushliteral(L, "easing");
    if (lua_rawget(L, arg) == LUA_TSTRING)
    {
        result = ToOption(L, -1, EasingNames, EasingValues);
    }

    if (result == std::nullopt)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "easing", lua_typename(L, LUA_TSTRING));
    }

    lua_pop(L, 1);
    return result.value();
}

static float GetDuration(lua_State* L, int arg)
{
    std::optional<float> result = std::nullopt;

    lua_pushliteral(L, "duration");
    if (lua_rawget(L, arg) == LUA_TNUMBER)
    {
        result = float(lua_tonumber(L, -1));
    }

    if (result == std::nullopt)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "duration", lua_typename(L, LUA_TNUMBER));
    }

    lua_pop(L, 1);
    return result.value();
}

static std::initializer_list<std::string> AnimationKindNames = {"oneshot", "repeating", "looping"};
static std::initializer_list<AnimationKind> AnimationKindValues = {AnimationKind::OneShot, AnimationKind::Repeating,
                                                                   AnimationKind::Looping};

static AnimationKind GetAnimationKind(lua_State* L, int arg)
{
    std::optional<AnimationKind> result = std::nullopt;

    lua_pushliteral(L, "kind");
    if (lua_rawget(L, arg) == LUA_TSTRING)
    {
        result = ToOption(L, -1, AnimationKindNames, AnimationKindValues);
    }

    if (result == std::nullopt)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "kind", lua_typename(L, LUA_TSTRING));
    }

    lua_pop(L, 1);
    return result.value();
}

static std::initializer_list<std::string> ValueKindNames = {"target", "offset"};
static std::initializer_list<ValueKind> ValueKindValues = {ValueKind::Target, ValueKind::Offset};

static ValueKind GetValueKind(lua_State* L, int arg)
{
    std::optional<ValueKind> result = std::nullopt;

    lua_pushliteral(L, "value_kind");
    if (lua_rawget(L, arg) == LUA_TSTRING)
    {
        result = ToOption(L, -1, ValueKindNames, ValueKindValues);
    }

    if (result == std::nullopt)
    {
        NovelRT::FieldTypeError(L, arg, lua_absindex(L, -1), "value_kind", lua_typename(L, LUA_TSTRING));
    }

    lua_pop(L, 1);
    return result.value();
}

int CreateAnimateCue(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TTABLE);

    auto speakerName = GetSpeakerName(L, 1);
    auto property = GetPropertyName(L, 1);
    auto key = GetKey(L, 1);
    auto easing = GetEasing(L, 1);
    auto duration = GetDuration(L, 1);
    auto kind = GetAnimationKind(L, 1);
    auto valueKind = GetValueKind(L, 1);
    auto length = lua_rawlen(L, 1);

    switch (length)
    {
        case 1:
        {
            if (lua_rawgeti(L, 1, 1) != LUA_TNUMBER)
            {
                int valueIdx = lua_absindex(L, -1);
                return NovelRT::FieldTypeError(L, 1, valueIdx, "[1]", lua_typename(L, LUA_TNUMBER));
            }

            double value = lua_tonumber(L, -1);
            return CreateCue(L, std::make_unique<AnimateCue<double>>(speakerName, property, key, easing, duration, kind,
                                                                     value, valueKind));
        }
        case 2:
        {
            NovelRT::Maths::GeoVector2F value;

            for (int i = 0; i < 2; i++)
            {
                if (lua_rawgeti(L, 1, i + 1) != LUA_TNUMBER)
                {
                    int valueIdx = lua_absindex(L, -1);
                    return NovelRT::FieldTypeError(L, 1, valueIdx, lua_pushfstring(L, "[%d]", i + 1),
                                                   lua_typename(L, LUA_TNUMBER));
                }

                *(reinterpret_cast<float*>(&value.x) + i) = float(lua_tonumber(L, -1));
            }

            return CreateCue(L, std::make_unique<AnimateCue<NovelRT::Maths::GeoVector2F>>(
                                    speakerName, property, key, easing, duration, kind, value, valueKind));
        }
        case 3:
        {
            NovelRT::Maths::GeoVector3F value;

            for (int i = 0; i < 3; i++)
            {
                if (lua_rawgeti(L, 1, i + 1) != LUA_TNUMBER)
                {
                    int valueIdx = lua_absindex(L, -1);
                    return NovelRT::FieldTypeError(L, 1, valueIdx, lua_pushfstring(L, "[%d]", i + 1),
                                                   lua_typename(L, LUA_TNUMBER));
                }

                *(reinterpret_cast<float*>(&value.x) + i) = float(lua_tonumber(L, -1));
            }

            return CreateCue(L, std::make_unique<AnimateCue<NovelRT::Maths::GeoVector3F>>(
                                    speakerName, property, key, easing, duration, kind, value, valueKind));
        }
        case 4:
        {
            NovelRT::Maths::GeoVector4F value;

            for (int i = 0; i < 4; i++)
            {
                if (lua_rawgeti(L, 1, i + 1) != LUA_TNUMBER)
                {
                    int valueIdx = lua_absindex(L, -1);
                    return NovelRT::FieldTypeError(L, 1, valueIdx, lua_pushfstring(L, "[%d]", i + 1),
                                                   lua_typename(L, LUA_TNUMBER));
                }

                *(reinterpret_cast<float*>(&value.x) + i) = float(lua_tonumber(L, -1));
            }

            std::cout << "Found four arguments!\n";

            return CreateCue(L, std::make_unique<AnimateCue<NovelRT::Maths::GeoVector4F>>(
                                    speakerName, property, key, easing, duration, kind, value, valueKind));
        }
        default:
        {
            return luaL_argerror(L, 1, lua_pushfstring(L, "Expected between 1 and 4 arguments, got %d", length));
        }
    }
}
