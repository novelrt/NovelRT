#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT License (MIT). See LICENCE.md in the repository root
// for more information.

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4275)
#endif

#include <NovelRT/Logging/Session.hpp>
#include <spdlog/async.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>
#include <utility>

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace NovelRT::Logging
{
    enum class LogLevel
    {
        Debug = SPDLOG_LEVEL_DEBUG,
        Info = SPDLOG_LEVEL_INFO,
        Warn = SPDLOG_LEVEL_WARN,
        Err = SPDLOG_LEVEL_ERROR,
        Off = SPDLOG_LEVEL_OFF
    };
    class LoggingService
    {
    private:
        std::shared_ptr<spdlog::logger> _logger;
        std::shared_ptr<Detail::LogGate> _gate;

        template<typename TWrite>
        void write(TWrite&& action) const
        {
            if (_logger != nullptr)
            {
                Detail::LogAdmission admission(_gate);
                if (admission)
                {
                    std::forward<TWrite>(action)();
                }
            }
        }
        inline void logDebug()
        {
        }
        inline void logWarning()
        {
        }
        inline void logError()
        {
        }
        inline void logInfo()
        {
        }

    public:
        LoggingService() noexcept;
        LoggingService(const std::string& core) noexcept;
        LoggingService(const std::string& core, LogLevel level) noexcept;

        void log(const std::string& message, LogLevel level) const;
        void logInfoLine(const std::string& message) const;
        void logErrorLine(const std::string& message) const;
        void logWarningLine(const std::string& message) const;
        void logDebugLine(const std::string& message) const;
        void logInternal(const std::string& message, LogLevel level);
        void setLogLevel(LogLevel level);
        void throwIfNullPtr(const void* const object, const std::string& exceptionMessage);
        void throwIfNotZero(int32_t error, const std::string& exceptionMessage);

        template<typename I, typename... IRest>
        void logInfo(I current, IRest... next) const
        {
            write([&] { _logger->info(fmt::runtime(current), std::forward<IRest>(next)...); });
        }
        template<typename E, typename... ERest>
        void logError(E current, ERest... next) const
        {
            write([&] { _logger->error(fmt::runtime(current), std::forward<ERest>(next)...); });
        }
        template<typename W, typename... WRest>
        void logWarning(W current, WRest... next) const
        {
            write([&] { _logger->warn(fmt::runtime(current), std::forward<WRest>(next)...); });
        }
        template<typename D, typename... DRest>
        void logDebug(D current, DRest... next) const
        {
            write([&] { _logger->debug(fmt::runtime(current), std::forward<DRest>(next)...); });
        }
    };

}
