#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <cstdint>
#include <memory>
#include <span>
#include <string>

#include <NovelRT/Scripting/LuaStateLock.hpp>

typedef struct lua_State lua_State;

namespace NovelRT::Scripting
{
    class DecisionTree;

    class ScriptManager : public std::enable_shared_from_this<ScriptManager>
    {
    private:
        struct CloseState
        {
            void operator()(lua_State*);
        };

        std::unique_ptr<lua_State, CloseState> _state;

        LuaStateLock _stateLock;
    public:
        explicit ScriptManager();
        ~ScriptManager() = default;

        ScriptManager(const ScriptManager&) = delete;
        ScriptManager(ScriptManager&&) = default;

        ScriptManager& operator=(const ScriptManager&) = delete;
        ScriptManager& operator=(ScriptManager&&) = default;

        lua_State* GetLuaState() const;

        void RequestAccessAndExecute(std::function<void(lua_State*)> task);

        std::unique_ptr<DecisionTree> LoadDecisionTree(std::span<const uint8_t> byteData);
        std::unique_ptr<DecisionTree> LoadDecisionTree(std::span<const uint8_t> byteData, std::string name);
    };
}
