#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include "NovelRT/Exceptions/NotSupportedException.hpp"
#include <NovelRT/Ecs/EntityHandle.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>
#include <NovelRT/Exceptions/InvalidOperationException.hpp>
#include <NovelRT/Utilities/Macros.hpp>

#include <concepts>
#include <ranges>
#include <type_traits>
#include <variant>
#include <vector>

namespace NovelRT::Ecs
{
    template<typename TComponent>
    concept AccumulatableComponent = requires(TComponent a, const TComponent& b)
    {
        {a += b}->std::same_as<TComponent&>;
    };

    template<typename TComponent>
    concept AssignableComponent = std::assignable_from<TComponent&, TComponent>;

    template<typename TComponent>
    concept Component = AssignableComponent<TComponent>;

    /**
     * @brief An ECS command list capable of deferring updates to an entity's components.
     */
    template<typename TEntity, Component TComponent>
    class CommandList
    {
    private:
        struct UpdateInstruction
        {
            TEntity Entity;
            TComponent Data;
        };

        struct AssignInstruction
        {
            TEntity Entity;
            TComponent Data;
        };

        struct RemoveInstruction
        {
            TEntity Entity;
        };

        struct ExecuteCommandListInstruction
        {
            CommandList<TEntity, TComponent> CmdList;
        };

        using Instruction =
            std::variant<UpdateInstruction, AssignInstruction, RemoveInstruction, ExecuteCommandListInstruction>;

        std::vector<Instruction> _instructions;

    public:
        explicit CommandList(int initialCapacity) noexcept : _instructions()
        {
            _instructions.reserve(initialCapacity);
        }

        CommandList() noexcept = default;

        /**
         * @brief Pushes in an update instruction for the given entity.
         *
         * @param entity The target entity within this particular ECS instance.
         * @param component The component to update. This will be accumulated with the current value.
         */
        void PushComponentUpdateInstruction(TEntity entity,
                                            const TComponent& component) requires AccumulatableComponent<TComponent>
        {
            _instructions.push_back(UpdateInstruction{.Entity = entity, .Data = component});
        }

        /**
         * @brief Queues a component assignment for the next frame.
         *
         * The assigned state replaces the existing component state.
         *
         * @param entity The target entity within this particular ECS instance.
         * @param component The component state to assign.
         */
        void PushComponentAssignmentInstruction(TEntity entity,
                                                TComponent& component) requires AssignableComponent<TComponent>
        {
            _instructions.push_back(AssignInstruction{.Entity = entity, .Data = component});
        }

        /**
         * @brief Queues a component removal for the next frame.
         *
         * @param entity The target entity within this particular ECS instance.
         */
        void PushComponentRemovalInstruction(TEntity entity)
        {
            _instructions.push_back(RemoveInstruction{.Entity = entity});
        }

        /**
         * @brief Queues a secondary command list for execution.
         *
         * @param cmdList the CommandList<TEntity, TComponent> to queue.
         */
        void PushExecuteCommandListInstruction(const CommandList<TEntity, TComponent>& cmdList)
        {
            _instructions.push_back(ExecuteCommandListInstruction{.CmdList = cmdList});
        }

        /**
         * @brief Returns true if the given entity is queued to be added.
         *
         * @param entity The entity that is being removed.
         */
        [[nodiscard]] bool IsAdded(TEntity entity) const
        {
            for (const auto& instruction : std::ranges::reverse_view(_instructions))
            {
                const auto* updateIt = std::get_if<UpdateInstruction>(&instruction);
                const auto* assignIt = std::get_if<AssignInstruction>(&instruction);
                if ((updateIt != nullptr && updateIt->Entity == entity) ||
                    (assignIt != nullptr && assignIt->Entity == entity))
                {
                    return true;
                }
            }

            return false;
        }

        /**
         * @brief Returns true if the given entity is queued to be removed.
         *
         * @param entity The entity that is being removed.
         */
        [[nodiscard]] bool IsRemoved(TEntity entity) const
        {
            // TODO: it may be worth changing this to a look-aside set
            for (const auto& instruction : std::ranges::reverse_view(_instructions))
            {
                const auto* it = std::get_if<RemoveInstruction>(&instruction);
                if (it != nullptr && it->Entity == entity)
                {
                    return true;
                }
            }

            return false;
        }

        /**
         * @brief Executes the contents of the command list on the given sparse set.
         *
         * @param sparseSet The sparse set to execute the commands on.
         */
        void Execute(SparseSet<TEntity, TComponent>& sparseSet)
        {
            for (auto& instruction : _instructions)
            {
                std::visit(
                    [&sparseSet](auto&& arg)
                    {
                        using TVisit = std::decay_t<decltype(arg)>;
                        if constexpr (std::is_same_v<TVisit, UpdateInstruction> ||
                                      std::is_same_v<TVisit, AssignInstruction>)
                        {

                            if (!sparseSet.ContainsKey(arg.Entity))
                            {
                                sparseSet.Insert(arg.Entity, arg.Data);
                                return;
                            }

                            if constexpr (std::is_same_v<TVisit, UpdateInstruction>)
                            {
                                // compiles out to a no-op if the component doesn't support it.
                                // No I couldn't think of a better way. - Matt J.
                                if constexpr (AccumulatableComponent<TComponent>)
                                {
                                    sparseSet[arg.Entity] += arg.Data;
                                }
                            }
                            else if constexpr (std::is_same_v<TVisit, AssignInstruction>)
                            {
                                sparseSet[arg.Entity] = arg.Data;
                            }
                            else
                            {
                                static_assert(false, "Non-exhaustive visitor!");
                            }
                        }
                        else if constexpr (std::is_same_v<TVisit, ExecuteCommandListInstruction>)
                        {
                            arg.CmdList.Execute(sparseSet);
                        }
                        else if constexpr (std::is_same_v<TVisit, RemoveInstruction>)
                        {
                            // Preserves old behaviour, where removing a nonexistent component
                            // was a no-op. - Matt J.
                            unused(sparseSet.TryRemove(arg.Entity));
                        }
                        else
                        {
                            static_assert(false, "Non-exhaustive visitor!");
                        }
                    },
                    instruction);
            }

            _instructions.clear();
        }
    };
}
