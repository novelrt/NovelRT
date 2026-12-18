// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Scripting/Cues/SetPoseCue.hpp>

#include "../Bindings.hpp"

#include <iostream>

struct SetPoseInfo
{
    SpeakerInfo* Speaker;
    std::pair<const std::string, PoseInfo>* Pose;
};

int CreateSetPoseCue(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TTABLE);

    SetPoseInfo info{};
    if (lua_getfield(L, 1, "speaker") == LUA_TUSERDATA)
    {
        info.Speaker = GetSpeaker(L, -1);
        lua_pop(L, 1);
    }

    if (info.Speaker == nullptr)
    {
        return NovelRT::FieldTypeError(L, 1, -1, "speaker", "Speaker");
    }

    if (lua_getfield(L, 1, "pose") == LUA_TSTRING)
    {
        std::size_t poseLength;
        const char* pose = luaL_tolstring(L, -1, &poseLength);
        lua_pop(L, 1);

        auto it = info.Speaker->Poses.find(std::string(pose, poseLength));
        if (it != info.Speaker->Poses.end())
            info.Pose = &*it;
    }

    if (info.Pose == nullptr)
    {
        return NovelRT::FieldTypeError(L, 1, -1, "pose", lua_typename(L, LUA_TSTRING));
    }


    return CreateCue(L, std::make_unique<NovelRT::Scripting::Cues::SetPoseCue>(info.Speaker->Name,
                                                                               NovelRT::Scripting::Cues::SetPoseCue::Pose
                                                                               {
                                                                                   .Name = info.Pose->first,
                                                                                   .Sprite = info.Pose->second.Sprite,
                                                                               }));
}
