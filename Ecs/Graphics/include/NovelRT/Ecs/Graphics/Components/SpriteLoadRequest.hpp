#pragma once
// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Graphics/RGBAColour.hpp>
#include <uuid.h>

namespace NovelRT::Ecs::Graphics::Components
{
    struct SpriteLoadRequest
    {
        uuids::uuid AssetId{};
        bool HasBeenLoadedFromDisk = false;
        uint64_t UploadIndex = 0ULL;

        [[nodiscard]] bool operator==(const SpriteLoadRequest& other) const noexcept
        {
            // semantically this always just represents the asset, so this is semantically
            // the correct comparison. - Matt J.
            return AssetId == other.AssetId;
        }

        [[nodiscard]] bool operator!=(const SpriteLoadRequest& other) const noexcept
        {
            return !(*this == other);
        }
    };
}
