#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information

#include <tbb/mutex.h>
#include <mutex>
// clang-format off
// Lua includes operate in this order.
#include <lua.h>
#include <lauxlib.h>
// clang-format on

#include <memory>
#include <functional>

namespace NovelRT::Scripting
{
    class LuaStateLock
    {
        private:
        std::unique_ptr<tbb::mutex> _mutex;
        lua_State* _state;

        public:
        LuaStateLock(lua_State* L) : _mutex(std::make_unique<tbb::mutex>()), _state(L) {}
        
        void RequestAccessAndExecute(std::function<void(lua_State*)> task)
        {
            std::scoped_lock lock(*_mutex);

            task(_state);
        }
    };

}