#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/SystemScheduler.hpp>
#include <NovelRT/Logging/Session.hpp>
#include <exception>

namespace NovelRT::Ecs
{
    template<typename TWork, typename TCompletion>
    requires Detail::ValidScheduleWithCompletion<TWork, TCompletion> void Catalogue::ScheduleWithCompletion(
        TWork&& work,
        TCompletion&& completion) noexcept
    {
        _scheduler->ScheduleWithCompletion(std::forward<TWork>(work), std::forward<TCompletion>(completion));
    }

    template<typename TWork, typename TCompletion>
    requires Detail::ValidScheduleWithCompletion<TWork, TCompletion> void SystemScheduler::ScheduleWithCompletion(
        TWork&& work,
        TCompletion&& completion) noexcept
    {
        _asyncArena->execute(
            [&]()
            {
                _asyncTasks->run(
                    [work = std::make_shared<std::decay_t<TWork>>(std::forward<TWork>(work)),
                     completion = std::make_shared<std::decay_t<TCompletion>>(std::forward<TCompletion>(completion)),
                     this]()
                    {
                        try
                        {
                            Logging::TraceAndRethrow(
                                [&]
                                {
                                    auto result = (*work)();

                                    _pendingCompletions.push(
                                        [completion, result = std::move(result)](Timing::Timestamp now,
                                                                                 Timing::Timestamp::duration delta,
                                                                                 Catalogue cat) mutable
                                        {
                                            Logging::TraceAndRethrow(
                                                [&] { (*completion)(now, delta, cat, std::move(result)); });
                                        });
                                });
                        }
                        catch (...)
                        {
                            _pendingCompletions.push(
                                [error = std::current_exception()](Timing::Timestamp, Timing::Timestamp::duration,
                                                                   Catalogue) { std::rethrow_exception(error); });
                        }
                    });
            });
    }
}
