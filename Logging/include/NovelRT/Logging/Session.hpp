// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <tbb/mutex.h>

namespace spdlog
{
    class logger;
}

namespace NovelRT::Logging
{
    [[nodiscard]] bool InitialiseLogging(const std::string& applicationName);
    [[nodiscard]] bool InitialiseLogging(const std::string& applicationName, const std::filesystem::path& logDirectory);
    [[nodiscard]] std::filesystem::path GetLogFilePath();
    [[nodiscard]] int RunWithExceptionLogging(const std::function<int()>& run);
    void TraceAndRethrow(const std::function<void()>& run);
    void ShutdownLogging();

    namespace Detail
    {
        struct LogGate;

        class LogAdmission
        {
        private:
            std::unique_lock<tbb::mutex> _lock;
            bool _accepting = false;

        public:
            explicit LogAdmission(const std::shared_ptr<LogGate>& gate);
            [[nodiscard]] explicit operator bool() const noexcept;
        };

        struct LoggerBinding
        {
            std::shared_ptr<spdlog::logger> Logger;
            std::shared_ptr<LogGate> Gate;
        };

        [[nodiscard]] LoggerBinding GetLogger(const std::string& name);
        void WriteFatal(const std::string& message, const std::string& trace);
    }
}
