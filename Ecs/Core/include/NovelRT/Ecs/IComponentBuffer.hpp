#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/EntityHandle.hpp>

#include <vector>

namespace NovelRT::Ecs
{
    class IComponentBuffer
    {
    protected:
        IComponentBuffer() = default;

    public:
        IComponentBuffer(const IComponentBuffer&) = default;
        IComponentBuffer(IComponentBuffer&&) = default;
        IComponentBuffer& operator=(const IComponentBuffer&) = default;
        IComponentBuffer& operator=(IComponentBuffer&&) = default;
        virtual ~IComponentBuffer() = default;

        virtual void PrepComponentBufferForFrame(const std::vector<EntityHandle>& destroyedEntities) noexcept = 0;
    };
}
