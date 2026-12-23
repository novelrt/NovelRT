// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/SystemScheduler.hpp>
#include <NovelRT/Logging/LoggingService.hpp>
#include <NovelRT/Logging/Session.hpp>
#include <NovelRT/Timing/Timestamp.hpp>
#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <thread>

namespace
{
    class SessionTest : public testing::Test
    {
    protected:
        std::filesystem::path logDirectory =
            std::filesystem::temp_directory_path() /
            ("novelrt-exception-test-" +
             std::to_string(std::chrono::high_resolution_clock::now().time_since_epoch().count()));

        void SetUp() override
        {
            ASSERT_TRUE(NovelRT::Logging::InitialiseLogging("TestGame", logDirectory));
        }

        void TearDown() override
        {
            NovelRT::Logging::ShutdownLogging();
            std::error_code ignored;
            std::filesystem::remove_all(logDirectory, ignored);
        }

        std::string ReadLog() const
        {
            std::ifstream input(NovelRT::Logging::GetLogFilePath());
            return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        }
    };

    int ThrowTestException()
    {
        throw std::runtime_error("test exception message");
    }

    void ThrowWorkerException()
    {
        throw std::runtime_error("worker exception message");
    }

    TEST_F(SessionTest, ReturnsTheApplicationExitCode)
    {
        EXPECT_EQ(NovelRT::Logging::RunWithExceptionLogging([] { return 7; }), 7);
    }

    TEST_F(SessionTest, HandlesUnknownExceptions)
    {
        EXPECT_EQ(NovelRT::Logging::RunWithExceptionLogging([]() -> int { throw 42; }), EXIT_FAILURE);

        const std::string log = ReadLog();

        EXPECT_NE(log.find("Unknown exception"), std::string::npos);
        EXPECT_NE(log.find("#0"), std::string::npos);
    }

    TEST_F(SessionTest, LogsExceptionAndThrowSiteStack)
    {
        EXPECT_EQ(NovelRT::Logging::RunWithExceptionLogging(ThrowTestException), EXIT_FAILURE);

        const std::string log = ReadLog();
        EXPECT_NE(log.find("test exception message"), std::string::npos);

        EXPECT_NE(log.find("#0"), std::string::npos);
// I am probably being paranoid with this but whatever. - Matt J.
#if !defined(NDEBUG)
        EXPECT_NE(log.find("ThrowTestException"), std::string::npos);
#endif
    }

    TEST_F(SessionTest, SharesLogAndDiscardsMessagesAfterFatal)
    {
        NovelRT::Logging::LoggingService engine("Engine");
        NovelRT::Logging::LoggingService graphics("Graphics");
        engine.logInfoLine("engine started");
        graphics.logWarningLine("graphics warning");

        EXPECT_EQ(NovelRT::Logging::RunWithExceptionLogging(ThrowTestException), EXIT_FAILURE);
        engine.logErrorLine("message after fatal");
        NovelRT::Logging::ShutdownLogging();

        const std::string log = ReadLog();
        const auto enginePosition = log.find("engine started");
        const auto graphicsPosition = log.find("graphics warning");
        const auto fatalPosition = log.find("Unhandled exception: test exception message");

        ASSERT_NE(enginePosition, std::string::npos);
        ASSERT_NE(graphicsPosition, std::string::npos);
        ASSERT_NE(fatalPosition, std::string::npos);
        EXPECT_LT(enginePosition, graphicsPosition);
        EXPECT_LT(graphicsPosition, fatalPosition);
        EXPECT_EQ(log.find("message after fatal"), std::string::npos);
    }

    TEST_F(SessionTest, RecordsCleanUpBeforeTheFatalEntry)
    {
        NovelRT::Logging::LoggingService logger("Lifetime");

        struct Cleanup
        {
            NovelRT::Logging::LoggingService& logger;
            ~Cleanup()
            {
                logger.logInfoLine("object destroyed");
            }
        };

        EXPECT_EQ(NovelRT::Logging::RunWithExceptionLogging(
                      [&]() -> int
                      {
                          Cleanup cleanup{logger};
                          throw std::runtime_error("failure after construction");
                      }),
                  EXIT_FAILURE);

        const std::string log = ReadLog();
        const auto cleanup = log.find("object destroyed");
        const auto fatal = log.find("Unhandled exception: failure after construction");

        ASSERT_NE(cleanup, std::string::npos);
        ASSERT_NE(fatal, std::string::npos);
        EXPECT_LT(cleanup, fatal);
    }

    TEST_F(SessionTest, CreatesASeparateFileForEachSession)
    {
        const auto first = NovelRT::Logging::GetLogFilePath();
        NovelRT::Logging::ShutdownLogging();

        ASSERT_TRUE(NovelRT::Logging::InitialiseLogging("TestGame", logDirectory));

        const auto second = NovelRT::Logging::GetLogFilePath();

        EXPECT_NE(first, second);
        EXPECT_TRUE(std::filesystem::exists(first));
        EXPECT_TRUE(std::filesystem::exists(second));
    }

    TEST_F(SessionTest, RunsWhenTheLogFileCannotBeOpened)
    {
        NovelRT::Logging::ShutdownLogging();
        const auto file = logDirectory / "not-a-directory";
        std::ofstream(file) << "file";

        EXPECT_FALSE(NovelRT::Logging::InitialiseLogging("TestGame", file));
        EXPECT_TRUE(NovelRT::Logging::GetLogFilePath().empty());
        EXPECT_EQ(NovelRT::Logging::RunWithExceptionLogging([] { return 7; }), 7);
    }

    TEST_F(SessionTest, CapturesWorkerTraceBeforeTheExceptionCrossesThreads)
    {
        const int result = NovelRT::Logging::RunWithExceptionLogging(
            []
            {
                std::exception_ptr exception;
                std::thread worker(
                    [&]
                    {
                        try
                        {
                            NovelRT::Logging::TraceAndRethrow(ThrowWorkerException);
                        }
                        catch (...)
                        {
                            exception = std::current_exception();
                        }
                    });
                worker.join();
                if (exception != nullptr)
                    std::rethrow_exception(exception);
                return 0;
            });

        EXPECT_EQ(result, EXIT_FAILURE);

        const std::string log = ReadLog();
        const auto worker = log.find("Worker exception (task trace): worker exception message");

        ASSERT_NE(worker, std::string::npos);
        EXPECT_EQ(log.find("Worker exception (task trace): worker exception message", worker + 1), std::string::npos);
        EXPECT_NE(log.find("Unhandled exception: worker exception message"), std::string::npos);
        EXPECT_NE(log.find("ThrowWorkerException"), std::string::npos);
    }

    TEST_F(SessionTest, CapturesExceptionsFromScheduledSystems)
    {
        const int result = NovelRT::Logging::RunWithExceptionLogging(
            []
            {
                NovelRT::Ecs::SystemScheduler scheduler(2);
                static_cast<void>(scheduler.RegisterSystem(
                    [](NovelRT::Timing::Timestamp, NovelRT::Timing::Timestamp::duration, NovelRT::Ecs::Catalogue)
                    { ThrowWorkerException(); }));
                scheduler.ExecuteIteration(NovelRT::Timing::Timestamp(), NovelRT::Timing::Timestamp::duration());
                return 0;
            });

        EXPECT_EQ(result, EXIT_FAILURE);
        const std::string log = ReadLog();
        EXPECT_NE(log.find("Worker exception (task trace): worker exception message"), std::string::npos);
        EXPECT_NE(log.find("Unhandled exception: worker exception message"), std::string::npos);
    }

    TEST_F(SessionTest, CapturesExceptionsFromAsyncWork)
    {
        const int result = NovelRT::Logging::RunWithExceptionLogging(
            []
            {
                NovelRT::Ecs::SystemScheduler scheduler(2);
                std::atomic_bool scheduled = false;
                static_cast<void>(scheduler.RegisterSystem(
                    [&](NovelRT::Timing::Timestamp, NovelRT::Timing::Timestamp::duration,
                        NovelRT::Ecs::Catalogue catalogue)
                    {
                        if (!scheduled.exchange(true))
                        {
                            catalogue.ScheduleWithCompletion(
                                []() -> int
                                {
                                    ThrowWorkerException();
                                    return 0;
                                },
                                [](NovelRT::Timing::Timestamp, NovelRT::Timing::Timestamp::duration,
                                   NovelRT::Ecs::Catalogue, int) {});
                        }
                    }));
                for (int iteration = 0; iteration < 2000; ++iteration)
                {
                    scheduler.ExecuteIteration(NovelRT::Timing::Timestamp(), NovelRT::Timing::Timestamp::duration());
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                return 0;
            });

        EXPECT_EQ(result, EXIT_FAILURE);

        const std::string log = ReadLog();
        const auto worker = log.find("Worker exception (task trace): worker exception message");

        ASSERT_NE(worker, std::string::npos);
        EXPECT_EQ(log.find("Worker exception (task trace): worker exception message", worker + 1), std::string::npos);
        EXPECT_NE(log.find("Unhandled exception: worker exception message"), std::string::npos);
        EXPECT_NE(log.find("ThrowWorkerException"), std::string::npos);
    }

    TEST_F(SessionTest, CapturesExceptionsFromAsyncCompletions)
    {
        const int result = NovelRT::Logging::RunWithExceptionLogging(
            []
            {
                NovelRT::Ecs::SystemScheduler scheduler(2);
                std::atomic_bool scheduled = false;
                static_cast<void>(scheduler.RegisterSystem(
                    [&](NovelRT::Timing::Timestamp, NovelRT::Timing::Timestamp::duration,
                        NovelRT::Ecs::Catalogue catalogue)
                    {
                        if (!scheduled.exchange(true))
                        {
                            catalogue.ScheduleWithCompletion(
                                [] { return 1; }, [](NovelRT::Timing::Timestamp, NovelRT::Timing::Timestamp::duration,
                                                     NovelRT::Ecs::Catalogue, int) { ThrowWorkerException(); });
                        }
                    }));
                for (int iteration = 0; iteration < 2000; ++iteration)
                {
                    scheduler.ExecuteIteration(NovelRT::Timing::Timestamp(), NovelRT::Timing::Timestamp::duration());
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                return 0;
            });

        EXPECT_EQ(result, EXIT_FAILURE);

        const std::string log = ReadLog();

        EXPECT_NE(log.find("Worker exception (task trace): worker exception message"), std::string::npos);
        EXPECT_NE(log.find("Unhandled exception: worker exception message"), std::string::npos);
    }

    TEST_F(SessionTest, FatalBoundaryDrainsMessagesAcceptedByAnotherThread)
    {
        NovelRT::Logging::LoggingService logger("Concurrent");
        std::atomic_bool ready = false;
        std::atomic_bool release = false;

        std::thread worker(
            [&]
            {
                for (int index = 0; index < 100; ++index)
                    logger.logInfo("before-boundary-{}", index);
                ready = true;
                while (!release.load())
                    std::this_thread::yield();
                logger.logInfoLine("after-boundary");
            });
        while (!ready.load())
            std::this_thread::yield();

        EXPECT_EQ(NovelRT::Logging::RunWithExceptionLogging(ThrowTestException), EXIT_FAILURE);

        release = true;
        worker.join();

        const std::string log = ReadLog();
        const auto lastMessage = log.find("before-boundary-99");
        const auto fatal = log.find("Unhandled exception: test exception message");

        ASSERT_NE(lastMessage, std::string::npos);
        ASSERT_NE(fatal, std::string::npos);
        EXPECT_LT(lastMessage, fatal);
        EXPECT_EQ(log.find("after-boundary"), std::string::npos);
    }

    TEST_F(SessionTest, FatalBoundaryRejectsConcurrentLogSubmissions)
    {
        NovelRT::Logging::LoggingService logger("Concurrent");
        std::atomic_bool running = true;
        std::atomic_int submitted = 0;

        std::thread worker(
            [&]
            {
                while (running.load())
                {
                    logger.logInfoLine("concurrent-message");
                    ++submitted;
                    std::this_thread::yield();
                }
            });
        while (submitted.load() < 20)
            std::this_thread::yield();

        NovelRT::Logging::Detail::WriteFatal("boundary test", "trace");
        running = false;
        worker.join();

        const std::string log = ReadLog();
        const auto fatal = log.find("Unhandled exception: boundary test");

        ASSERT_NE(fatal, std::string::npos);
        EXPECT_NE(log.find("concurrent-message"), std::string::npos);
        EXPECT_EQ(log.find("concurrent-message", fatal), std::string::npos);
    }
}
