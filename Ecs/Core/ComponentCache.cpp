// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/ComponentCache.hpp>
#include <NovelRT/Ecs/EntityHandle.hpp>

#include <memory>

namespace NovelRT::Ecs
{
    ComponentCache::ComponentCache(size_t poolSize) noexcept
        : _componentMap{}, _poolSize(poolSize), _bufferPrepEvent(Utilities::Event<const std::vector<EntityHandle>&>())
    {
    }

    IComponentBuffer* ComponentCache::GetComponentBufferById(ComponentTypeId id) const
    {
        return _componentMap.at(id).get();
    }

    void ComponentCache::PrepAllBuffersForNextFrame(const std::vector<EntityHandle>& entitiesToDelete) noexcept
    {
        _bufferPrepEvent(entitiesToDelete);
    }
    [[nodiscard]] std::vector<IComponentBuffer*> ComponentCache::GetAllComponentBuffers() const noexcept
    {
        std::vector<IComponentBuffer*> returnCollection{};
        returnCollection.reserve(_componentMap.size());

        for (const auto& pair : _componentMap)
        {
            returnCollection.emplace_back(pair.second.get());
        }

        return returnCollection;
    }

} // namespace NovelRT::Ecs
