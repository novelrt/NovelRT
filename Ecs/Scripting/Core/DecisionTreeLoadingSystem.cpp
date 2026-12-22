// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentView.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>

#include <NovelRT/Ecs/Scripting/Components/DecisionTreeLoadRequest.hpp>
#include <NovelRT/Ecs/Scripting/Components/LoadingDecisionTree.hpp>
#include <NovelRT/Ecs/Scripting/Components/LoadedDecisionTree.hpp>
#include <NovelRT/Ecs/Scripting/DecisionTreeLoadingSystem.hpp>

#include <NovelRT/Scripting/DecisionTree.hpp>

#include <algorithm>

struct NovelRT::Ecs::Scripting::DecisionTreeLoadingSystem::LoadRequest
{
    NovelRT::Ecs::EntityHandle entity;
    uuids::uuid assetId;
};

struct NovelRT::Ecs::Scripting::DecisionTreeLoadingSystem::LoadResult
{
    NovelRT::Ecs::EntityHandle entity;
    uuids::uuid assetId;
    NovelRT::Scripting::DecisionTree* decisionTree;
};

auto NovelRT::Ecs::Scripting::DecisionTreeLoadingSystem::GetLoadRequests(
    ComponentView<Components::DecisionTreeLoadRequest>& requests,
    ComponentView<Components::LoadingDecisionTree>& loadingTrees,
    ComponentView<Components::LoadedDecisionTree>& loadedTrees) -> std::vector<LoadRequest>
{
    std::vector<LoadRequest> result{};

    for (const auto& [entity, component] : requests)
    {
        if (!loadingTrees.HasComponent(entity) && !loadedTrees.HasComponent(entity))
        {
            result.emplace_back(entity, component.assetId);
        }
    }

    return result;
}

NovelRT::Ecs::Scripting::DecisionTreeLoadingSystem::DecisionTreeLoadingSystem(
    const std::shared_ptr<NovelRT::Scripting::ScriptManager>& manager,
    const std::shared_ptr<NovelRT::ResourceManagement::ResourceLoader>& resourceLoader)
    : _scriptManager{manager}, _resourceLoader{resourceLoader}
{
}

void NovelRT::Ecs::Scripting::DecisionTreeLoadingSystem::Update(Timing::Timestamp /* now */,
                                                                Timing::Timestamp::duration /* delta */,
                                                                Catalogue catalogue)
{
    auto [loadRequests, loadingTrees, loadedTrees] = catalogue.GetComponentViews<Components::DecisionTreeLoadRequest, Components::LoadingDecisionTree, Components::LoadedDecisionTree>();
    if (loadRequests.begin() == loadRequests.end())
    {
        return;
    }

    auto requests = GetLoadRequests(loadRequests, loadingTrees, loadedTrees);
    for (const auto& request : requests)
    {
        loadingTrees.AddComponent(request.entity, { .assetId = request.assetId });
    }

    catalogue.ScheduleWithCompletion(
        [requests = std::move(requests), loader = _resourceLoader, manager = _scriptManager, &mutex = _loadingMutex]()
        {
            std::scoped_lock lock(mutex);

            std::vector<std::pair<EntityHandle, NovelRT::ResourceManagement::ScriptMetadata>> sources(requests.size());
            std::transform(requests.begin(), requests.end(), sources.begin(), [&loader](const auto& request)
                           { return std::make_pair(request.entity, loader->LoadScript(request.assetId)); });

            std::vector<LoadResult> results(requests.size());
            std::transform(sources.begin(), sources.end(), results.begin(),
                           [&manager](const auto& pair)
                           {
                               return LoadResult{pair.first, pair.second.databaseHandle,
                                                 manager->LoadDecisionTree(pair.second.scriptCode).release()};
                           });

            return results;
        },
        [](Timing::Timestamp /* now */, Timing::Timestamp::duration /* delta */, Catalogue catalogue,
           std::vector<LoadResult> results)
        {
            auto [loadingTrees, loadedTrees] = catalogue.GetComponentViews<Components::LoadingDecisionTree, Components::LoadedDecisionTree>();
            std::for_each(results.begin(), results.end(),
                          [&loadingTrees, &loadedTrees](auto& result)
                          {
                              loadingTrees.RemoveComponent(result.entity);

                              loadedTrees.PushComponentUpdateInstruction(
                                  result.entity,
                                  Components::LoadedDecisionTree{
                                      result.assetId,
                                      new std::shared_ptr<NovelRT::Scripting::DecisionTree>(result.decisionTree)});
                          });
        });
}
