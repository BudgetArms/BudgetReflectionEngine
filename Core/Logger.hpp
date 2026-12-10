#pragma once

#include <filesystem>
#include <source_location>
#include <string>
#include <unordered_map>

#include "Core/Color.hpp"


#define FUNCTION_NAME __FUNCTION__


namespace bae
{
    enum class LogVerbosity
    {
        None,
        Fatal,
        Error,
        Warning,
        Success,
        Normal,
        Verbose,
        VeryVerbose,
        All = VeryVerbose
    };


    class Logger
    {
    public:
        virtual ~Logger() = default;

        Logger(const Logger&)            = delete;
        Logger(Logger&&)                 = delete;
        Logger& operator=(const Logger&) = delete;
        Logger& operator=(Logger&&)      = delete;


        static void Initialize(const std::string& gameName, LogVerbosity verbosity,
                               const std::source_location& location = std::source_location::current());

        static void LogCustom(const std::string& message, const std::string& prefix, const Color& color,
                              bool bPrintToFile                    = true,
                              const std::source_location& location = std::source_location::current());

        static void LogFatal(const std::string& message, bool bPrintToFile = true,
                             const std::source_location& location          = std::source_location::current());
        static void LogError(const std::string& message, bool bPrintToFile = true,
                             const std::source_location& location          = std::source_location::current());
        static void LogWarning(const std::string& message, bool bPrintToFile = true,
                               const std::source_location& location          = std::source_location::current());
        static void LogSuccess(const std::string& message, bool bPrintToFile = true,
                               const std::source_location& location          = std::source_location::current());
        static void LogNormal(const std::string& message, bool bPrintToFile = true,
                              const std::source_location& location          = std::source_location::current());
        static void LogVerbose(const std::string& message, bool bPrintToFile = true,
                               const std::source_location& location          = std::source_location::current());
        static void LogVeryVerbose(const std::string& message, bool bPrintToFile = true,
                                   const std::source_location& location          = std::source_location::current());


        [[nodiscard]] static Color GetVerbosityColor(LogVerbosity verbosity);
        [[nodiscard]] static std::string_view GetVerbosityPrefix(LogVerbosity verbosity);

        static void SetConsoleColor(const Color& color);

        [[nodiscard]] static Color GetLogColor();
        static void SetLogColor(const Color& color);

        static LogVerbosity GetLogVerbosity();


        static void DebugPrintAllColors();
        static void DebugPrintAllVerbosity();


        inline static bool m_bRemoveLogFunctionParameters{ true };

    protected:
        Logger() = default;

        [[nodiscard]] static std::string SanitizeFunctionNameSignature(std::string functionName);

        static void ForceSetConsoleColor([[maybe_unused]] const Color& color);

        static void PrintLog(const std::string& message, LogVerbosity verbosity,
                             const std::source_location& location);

        static void PrintLog(const std::string& message, const std::string_view& prefix, const Color& color,
                             const std::source_location& location);

        static void PrintToLogFile(const std::string& message, LogVerbosity verbosity,
                                   const std::source_location& location);

        static void PrintToLogFile(const std::string& message, const std::string_view& prefix,
                                   const std::source_location& location);

        static void CreateLogFile(const std::string& gameName);

        inline static bool m_bIsInitialized{};
        inline static LogVerbosity m_LogVerbosity{ LogVerbosity::Normal };
        inline static Color m_LogColor{ Color::White };
        inline static std::filesystem::path m_LogFileDirectory{ "Logs" };
        inline static std::string m_LogFileName{};

        static constexpr Color m_LoggerErrorColor{ Color::Magenta };
        static constexpr std::string_view m_LoggerErrorPrefix{ "LOGGER_ERROR" };

        inline static std::unordered_map<LogVerbosity, std::tuple<Color, std::string_view>> m_VerbosityData
        {
            { LogVerbosity::Fatal, { Color::DarkRed, "FATAL" } },
            { LogVerbosity::Error, { Color::Red, "ERROR" } },
            { LogVerbosity::Warning, { Color::Orange, "WARNING" } },
            { LogVerbosity::Success, { Color::LightGreen, "SUCCESS" } },
            { LogVerbosity::Normal, { Color::White, "LOG" } },
            { LogVerbosity::Verbose, { Color::Gray, "VERBOSE" } },
            { LogVerbosity::VeryVerbose, { Color::DarkGray, "VERYVERBOSE" } },
        };
    };
}
