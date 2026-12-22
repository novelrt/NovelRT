// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/ResourceManagement/ResourceLoader.hpp>
#include <algorithm>

#include <mutex>

namespace NovelRT::ResourceManagement
{
    uuids::uuid ResourceLoader::RegisterAsset(const std::filesystem::path& filePath)
    {

        auto returnValue = RegisterAssetNoFileWrite(filePath);
        // WriteAssetDatabaseFile();
        return returnValue;
    }

    uuids::uuid ResourceLoader::RegisterAssetNoFileWrite(const std::filesystem::path& filePath)
    {
        static auto generator = []
        {
            std::random_device rd;
            auto seedData = std::array<int, std::mt19937::state_size>{};
            std::ranges::generate(seedData, std::ref(rd));
            std::seed_seq seq(seedData.begin(), seedData.end());
            return std::mt19937(seq);
        }();

        static uuids::uuid_random_generator gen{generator};

        std::lock_guard guard(*_diskOperationMutex);

        if (!_hasLoadedAssetDatabase)
        {
            _hasLoadedAssetDatabase = true;
            // LoadAssetDatabaseFile();
        }

        auto& pathGuidMap = GetFilePathsToGuidsMap();

        auto it = pathGuidMap.find(filePath);

        if (it == pathGuidMap.end())
        {
            auto& guidPathMap = GetGuidsToFilePathsMap();

            uuids::uuid guid = gen();

            while (guidPathMap.contains(guid))
            {
                guid = gen();
            }

            guidPathMap.emplace(guid, filePath);
            pathGuidMap.emplace(filePath, guid);
            return guid;
        }

        return it->second;
    }

    void ResourceLoader::UnregisterAssetNoFileWrite(uuids::uuid assetId)
    {
        std::lock_guard guard(*_diskOperationMutex);

        auto path = _guidsToFilePathsMap.at(assetId);

        _filePathsToGuidsMap.erase(path);
        _guidsToFilePathsMap.erase(assetId);
    }

    std::optional<uuids::uuid> ResourceLoader::TryGetAssetIdBasedOnFilePath(
        const std::filesystem::path& pathToAsset) const noexcept
    {
        std::optional<uuids::uuid> returnOptional{};

        // scoped for the lock - Matt J.
        {
            std::lock_guard guard(*_diskOperationMutex);

            const auto& map = _filePathsToGuidsMap;
            auto it = map.find(pathToAsset);

            if (it != map.end())
            {
                returnOptional = it->second;
            }
        }

        return returnOptional;
    }

    std::optional<std::filesystem::path> ResourceLoader::TryGetFilePathBasedOnAssetId(
        uuids::uuid assetId) const noexcept
    {
        std::optional<std::filesystem::path> returnOptional{};

        // scoped for the lock - Matt J.
        {
            std::lock_guard guard(*_diskOperationMutex);

            const auto& map = _guidsToFilePathsMap;
            auto it = map.find(assetId);

            if (it != map.end())
            {
                returnOptional = it->second;
            }
        }

        return returnOptional;
    }

    std::vector<uuids::uuid> ResourceLoader::GetAssetIdsByExtension(const std::filesystem::path& extension) const
    {
        std::lock_guard guard(*_diskOperationMutex);

        std::vector<uuids::uuid> assetIds{};

        for (const auto& [assetId, path] : _guidsToFilePathsMap)
        {
            if (path.extension() == extension)
            {
                assetIds.push_back(assetId);
            }
        }

        return assetIds;
    }
}
