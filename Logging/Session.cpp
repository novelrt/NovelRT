// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Logging/Session.hpp>
#include <NovelRT/Utilities/Macros.hpp>

#include <cpptrace/from_current.hpp>
#include <spdlog/async.h>
#include <spdlog/details/os.h>
#include <spdlog/pattern_formatter.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/dist_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <portable-file-dialogs.h>
#include <tbb/mutex.h>

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <format>
#include <fstream>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
// we need this for %LOCALAPPDATA% - Matt J.
#include <windows.h>
#endif

namespace NovelRT::Logging
{
    namespace Detail
    {
        struct LogGate
        {
            tbb::mutex Mutex;
            bool Accepting = true;
        };
    }

    namespace
    {
        struct SessionState
        {
            std::shared_ptr<Detail::LogGate> Gate = std::make_shared<Detail::LogGate>();
            std::shared_ptr<spdlog::sinks::dist_sink_mt> Output = std::make_shared<spdlog::sinks::dist_sink_mt>();
            std::shared_ptr<spdlog::sinks::basic_file_sink_mt> File;
            std::shared_ptr<spdlog::details::thread_pool> Pool;
            std::unordered_map<std::string, std::shared_ptr<spdlog::logger>> Loggers;
            std::filesystem::path LogPath;
            std::mutex CloseMutex;
            bool Initialised = false;

            SessionState()
            {
                auto console = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
                console->set_formatter(std::make_unique<spdlog::pattern_formatter>(spdlog::pattern_time_type::utc));
                Output->add_sink(console);
#ifdef NDEBUG
                Pool = std::make_shared<spdlog::details::thread_pool>(8192, 1);
#endif
            }
        };

        struct SessionRegistry
        {
            std::mutex Mutex;
            std::shared_ptr<SessionState> Current;
        };

        [[nodiscard]] SessionRegistry& GetRegistry()
        {
            static SessionRegistry registry;
            return registry;
        }

        [[nodiscard]] std::shared_ptr<SessionState> GetCurrentSession()
        {
            auto& registry = GetRegistry();
            std::lock_guard lock(registry.Mutex);
            if (registry.Current == nullptr)
            {
                registry.Current = std::make_shared<SessionState>();
            }
            return registry.Current;
        }

        void EnsureConsoleSession()
        {
            auto& registry = GetRegistry();
            std::lock_guard registryLock(registry.Mutex);
            if (registry.Current != nullptr)
            {
                const auto previous = registry.Current;
                std::lock_guard gateLock(previous->Gate->Mutex);
                if (previous->Gate->Accepting)
                {
                    previous->Initialised = true;
                    return;
                }
            }
            registry.Current = std::make_shared<SessionState>();
            registry.Current->Initialised = true;
        }

        [[nodiscard]] std::string GetSafeApplicationName(std::string name)
        {
            for (char& character : name)
            {
                const auto value = static_cast<unsigned char>(character);

                if (value < 32 || std::string("/\\<>:\"|?*").find(character) != std::string::npos)
                {
                    character = '_';
                }
            }
            if (name.empty() || name == "." || name == "..")
            {
                return "NovelRT";
            }
            return name;
        }

        [[nodiscard]] std::filesystem::path GetPathFromUtf8(const std::string& text)
        {
            std::u8string utf8;
            utf8.reserve(text.size());
            for (char character : text)
            {
                utf8.push_back(static_cast<char8_t>(static_cast<unsigned char>(character)));
            }
            return {utf8};
        }

        [[nodiscard]] std::filesystem::path DefaultLogDirectory(const std::string& applicationName)
        {
            // this whole function angers me but I don't have another solution right now since it's all very
            // platform-specific where logs actually end up. God is dead. - Matt J.
            const auto name = GetPathFromUtf8(GetSafeApplicationName(applicationName));
#ifdef _WIN32
            const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);

            if (length == 0)
            {
                throw std::runtime_error("LOCALAPPDATA is not available");
            }

            std::vector<wchar_t> buffer(length);

            const DWORD written = GetEnvironmentVariableW(L"LOCALAPPDATA", buffer.data(), length);

            if (written == 0 || written >= length)
            {
                throw std::runtime_error("Unable to read LOCALAPPDATA");
            }

            return std::filesystem::path(buffer.data()) / name / "Logs";
#else
            const char* home = std::getenv("HOME");
#ifdef __APPLE__
            if (home == nullptr || *home == '\0')
            {
                throw std::runtime_error("HOME is not available");
            }

            return std::filesystem::path(home) / "Library" / "Logs" / name;
#else
            const char* xdgState = std::getenv("XDG_STATE_HOME");

            if (xdgState != nullptr && *xdgState != '\0')
            {
                std::filesystem::path statePath(xdgState);
                if (statePath.is_absolute())
                {
                    return statePath / name / "Logs";
                }
            }

            if (home == nullptr || *home == '\0')
            {
                throw std::runtime_error("HOME is not available");
            }

            return std::filesystem::path(home) / ".local" / "state" / name / "Logs";
#endif
#endif
        }

        [[nodiscard]] std::string GetTimestamp()
        {
            // the data this returns has a weird offset in the year for some reason? I'm guessing
            // it's some stdlib thing but I don't care enough to figure it out right now. - Matt J.
            const auto utc = spdlog::details::os::gmtime();

            return std::format("{:04}-{:02}-{:02}-{:02}-{:02}-{:02}-UTC", utc.tm_year + 1900, utc.tm_mon + 1,
                               utc.tm_mday, utc.tm_hour, utc.tm_min, utc.tm_sec);
        }

        [[nodiscard]] bool ReserveFile(const std::filesystem::path& path)
        {
            if (std::filesystem::exists(path))
            {
                return false;
            }

            std::ofstream file(path, std::ios::binary | std::ios::app);
            if (!file)
            {
                throw std::runtime_error("Unable to create log file");
            }

            return true;
        }

        [[nodiscard]] std::filesystem::path CreateLogPath(const std::string& applicationName,
                                                          const std::filesystem::path& directory)
        {
            std::filesystem::create_directories(directory);
            const std::string prefix = GetSafeApplicationName(applicationName) + "-" + GetTimestamp();

            // This is probably only ever going to run the once but just in case our unit tests blow up
            // or a game launcher does something stupid... - Matt J.
            for (size_t attempt = 0; attempt < 10000; attempt++)
            {
                const std::string suffix = attempt == 0 ? "" : "-" + std::to_string(attempt);
                const auto path = directory / GetPathFromUtf8(prefix + suffix + ".log");
                if (ReserveFile(path))
                {
                    return path;
                }
            }

            throw std::runtime_error("Unable to choose a unique log filename");
        }

        void UnregisterLoggers(const std::shared_ptr<SessionState>& session)
        {
            auto& registry = GetRegistry();
            std::lock_guard lock(registry.Mutex);

            for (const auto& [name, logger] : session->Loggers)
            {
                if (spdlog::get(name) == logger)
                {
                    spdlog::drop(name);
                }
            }
        }

        [[nodiscard]] std::string DescribeException(const std::exception_ptr& exception)
        {
            try
            {
                if (exception != nullptr)
                {
                    std::rethrow_exception(exception);
                }
            }
            catch (const std::exception& error)
            {
                return error.what();
            }
            catch (...)
            {
                return "Unknown exception";
            }

            return "Unknown exception";
        }

        [[nodiscard]] std::string GetCurrentTrace()
        {
            const auto& trace = cpptrace::from_current_exception();
            return trace.empty() ? "Stack trace unavailable" : trace.to_string();
        }
    }

    bool InitialiseLogging(const std::string& applicationName)
    {
        try
        {
            return InitialiseLogging(applicationName, DefaultLogDirectory(applicationName));
        }
        catch (const std::exception& error)
        {
            EnsureConsoleSession();
            std::cerr << "Unable to initialise file logging: " << error.what() << '\n';

            return false;
        }
    }

    bool InitialiseLogging(const std::string& applicationName, const std::filesystem::path& logDirectory)
    {
        auto& registry = GetRegistry();
        std::lock_guard registryLock(registry.Mutex);

        if (registry.Current == nullptr)
        {
            registry.Current = std::make_shared<SessionState>();
        }
        else
        {
            const auto previous = registry.Current;
            std::lock_guard gateLock(previous->Gate->Mutex);
            if (!previous->Gate->Accepting)
            {
                registry.Current = std::make_shared<SessionState>();
            }
        }

        const auto session = registry.Current;
        std::lock_guard gateLock(session->Gate->Mutex);
        if (session->Initialised)
        {
            return session->File != nullptr;
        }
        session->Initialised = true;
        try
        {
            const auto path = CreateLogPath(applicationName, logDirectory);
            auto file = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path.native(), false);
            file->set_formatter(std::make_unique<spdlog::pattern_formatter>(spdlog::pattern_time_type::utc));
            session->Output->add_sink(file);
            session->File = std::move(file);
            session->LogPath = path;
            return true;
        }
        catch (const std::exception& error)
        {
            std::cerr << "Unable to initialise file logging: " << error.what() << '\n';
            return false;
        }
    }

    std::filesystem::path GetLogFilePath()
    {
        auto& registry = GetRegistry();
        std::lock_guard lock(registry.Mutex);
        return registry.Current == nullptr ? std::filesystem::path{} : registry.Current->LogPath;
    }

    namespace Detail
    {
        LoggerBinding GetLogger(const std::string& name)
        {
            auto& registry = GetRegistry();
            std::lock_guard registryLock(registry.Mutex);
            if (registry.Current == nullptr)
            {
                registry.Current = std::make_shared<SessionState>();
            }
            const auto session = registry.Current;
            std::lock_guard gateLock(session->Gate->Mutex);
            if (!session->Gate->Accepting)
            {
                return {.Logger = nullptr, .Gate = session->Gate};
            }
            const auto existing = session->Loggers.find(name);
            if (existing != session->Loggers.end())
            {
                return {.Logger = existing->second, .Gate = session->Gate};
            }

            std::shared_ptr<spdlog::logger> logger;

#ifndef NDEBUG
            logger = std::make_shared<spdlog::logger>(name, session->Output);
#else
            logger = std::make_shared<spdlog::async_logger>(name, session->Output, session->Pool,
                                                            spdlog::async_overflow_policy::block);
#endif
            if (spdlog::get(name) == nullptr)
            {
                try
                {
                    spdlog::register_logger(logger);
                }
                catch (const spdlog::spdlog_ex&)
                {
                    if (spdlog::get(name) == nullptr)
                    {
                        throw;
                    }
                }
            }

            session->Loggers.emplace(name, logger);
            return {.Logger = std::move(logger), .Gate = session->Gate};
        }

        LogAdmission::LogAdmission(const std::shared_ptr<LogGate>& gate)
        {
            if (gate == nullptr)
            {
                return;
            }

            _lock = std::unique_lock(gate->Mutex);
            _accepting = gate->Accepting;
        }

        LogAdmission::operator bool() const noexcept
        {
            return _accepting;
        }

        void WriteFatal(const std::string& message, const std::string& trace)
        {
            const auto session = GetCurrentSession();
            std::lock_guard closeLock(session->CloseMutex);
            std::shared_ptr<spdlog::details::thread_pool> pool;

            {
                std::lock_guard gateLock(session->Gate->Mutex);

                if (!session->Gate->Accepting)
                {
                    return;
                }

                session->Gate->Accepting = false;
                pool = std::move(session->Pool);
            }

            // Stop messages pouring in once we're failing fast. Everything else
            // after this is bollocks. - Matt J.
            pool.reset();

            if (session->File != nullptr)
            {
                spdlog::logger fatal("Fatal", session->File);
                fatal.error("Unhandled exception: {}\n{}", message, trace);
                fatal.flush();

                const auto utf8Path = session->LogPath.u8string();
                const std::string path(utf8Path.begin(), utf8Path.end());

                pfd::message(
                    "Fatal error in game",
                    "We're sorry, something went wrong and NovelRT could not recover! More information below:\n\n" +
                        message + "\n\nLog file:\n" + path,
                    pfd::choice::ok, pfd::icon::error)
                    .result();
            }
            else
            {
                pfd::message(
                    "Fatal error in game",
                    "We're sorry, something went wrong and NovelRT could not recover! More information below:\n\n" +
                        message +

                        "\n\nWe were unable to write a log file on your system at this time to provide more "
                        "information.",
                    pfd::choice::ok, pfd::icon::error)
                    .result();
            }

            std::cerr << "Unhandled exception: " << message << '\n' << trace << '\n';

            UnregisterLoggers(session);
        }
    }

    void ShutdownLogging()
    {
        const auto session = GetCurrentSession();
        std::lock_guard closeLock(session->CloseMutex);
        std::shared_ptr<spdlog::details::thread_pool> pool;

        {
            std::lock_guard gateLock(session->Gate->Mutex);

            if (!session->Gate->Accepting)
            {
                return;
            }

            session->Gate->Accepting = false;
            pool = std::move(session->Pool);
        }

        pool.reset();
        session->Output->flush();
        UnregisterLoggers(session);
    }

    int RunWithExceptionLogging(const std::function<int()>& run)
    {
        int result = EXIT_SUCCESS;

        auto report = [&](const char* message)
        {
            const auto trace = GetCurrentTrace();
            Detail::WriteFatal(message, trace);
            result = EXIT_FAILURE;
        };

        cpptrace::try_catch([&] { result = run(); }, [&](const std::exception& error) { report(error.what()); },
                            [&] { report("Unknown exception"); });

        return result;
    }

    void TraceAndRethrow(const std::function<void()>& run)
    {
        CPPTRACE_TRY
        {
            run();
        }
        CPPTRACE_CATCH(...)
        {
            const auto exception = std::current_exception();
            try
            {
                const auto trace = GetCurrentTrace();
                const auto message = DescribeException(exception);
                const auto binding = Detail::GetLogger("Worker");
                if (binding.Logger != nullptr)
                {
                    Detail::LogAdmission admission(binding.Gate);
                    if (admission)
                    {
                        binding.Logger->error("Worker exception (task trace): {}\n{}", message, trace);
                    }
                }
            }
            catch (...)
            {
                // shut up clangd. This shouldn't be an issue in this case. - Matt J.
                unused(std::fputs("Failed to report the worker exception.\n", stderr));
            }
            throw;
        }
    }
}
