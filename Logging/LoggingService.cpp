// Copyright © Matt Jones and Contributors. Licensed under the MIT License (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Exceptions/NullPointerException.hpp>
#include <NovelRT/Logging/BuiltInLogSections.hpp>
#include <NovelRT/Logging/LoggingService.hpp>
#include <NovelRT/Utilities/Macros.hpp>
#include <iostream>

namespace NovelRT::Logging
{

    LoggingService::LoggingService() noexcept : LoggingService(Logging::CONSOLE_LOG_GENERIC)
    {
    }

    LoggingService::LoggingService(const std::string& core) noexcept
#ifndef NDEBUG
        : LoggingService(core, LogLevel::Debug)
#else
        : LoggingService(core, LogLevel::Info)
#endif
    {
    }

    LoggingService::LoggingService(const std::string& core, LogLevel level) noexcept
    {
        try
        {
            auto binding = Detail::GetLogger(core);
            _logger = std::move(binding.Logger);
            _gate = std::move(binding.Gate);
            setLogLevel(level);
        }
        catch (const std::exception& ex)
        {
            std::cerr << "Log System failed to initialize: " << ex.what() << std::endl;
        }
    }

    void LoggingService::log(const std::string& message, LogLevel level) const
    {
        write(
            [&]
            {
                switch (level)
                {
                    case LogLevel::Debug:
                        _logger->debug("{}", message);
                        break;
                    case LogLevel::Info:
                        _logger->info("{}", message);
                        break;
                    case LogLevel::Warn:
                        _logger->warn("{}", message);
                        break;
                    case LogLevel::Err:
                        _logger->error("{}", message);
                        break;
                    case LogLevel::Off:
                        break;
                }
            });
    }

    void LoggingService::logInfoLine(const std::string& message) const
    {
        write([&] { _logger->info("{}", message); });
    }

    void LoggingService::logErrorLine(const std::string& message) const
    {
        write([&] { _logger->error("{}", message); });
    }

    void LoggingService::logWarningLine(const std::string& message) const
    {
        write([&] { _logger->warn("{}", message); });
    }

    void LoggingService::logDebugLine(const std::string& message) const
    {
        write([&] { _logger->debug("{}", message); });
    }

    void LoggingService::logInternal(const std::string& message, LogLevel level)
    {
#ifndef NDEBUG
        log(message, level);
#else
        unused(message);
        unused(level);
#endif
    }

    void LoggingService::setLogLevel(LogLevel level)
    {
        if (_logger == nullptr)
            return;
        switch (level)
        {
            case LogLevel::Debug:
                _logger->set_level(spdlog::level::level_enum::debug);
                break;
            case LogLevel::Info:
                _logger->set_level(spdlog::level::level_enum::info);
                break;
            case LogLevel::Warn:
                _logger->set_level(spdlog::level::level_enum::warn);
                break;
            case LogLevel::Err:
                _logger->set_level(spdlog::level::level_enum::err);
                break;
            case LogLevel::Off:
                _logger->set_level(spdlog::level::level_enum::off);
                break;
        }
    }

    void LoggingService::throwIfNullPtr(const void* const object, const std::string& exceptionMessage)
    {
        if (object != nullptr)
            return;
        logError(exceptionMessage);
        throw Exceptions::NullPointerException(exceptionMessage);
    }

    void LoggingService::throwIfNotZero(int32_t error, const std::string& exceptionMessage)
    {
        if (error == 0)
            return;
        logError(exceptionMessage);
        throw std::runtime_error(exceptionMessage);
    }
} // namespace NovelRT
