#include "Logger.hpp"

#include <array>
#include <fstream>
#include <print>
#include <regex>

#include "Core/TimePoint.hpp"
#include "Core/Utils.hpp"


using namespace bae;


void Logger::Initialize(const std::string& gameName, const LogVerbosity verbosity, const std::source_location& location)
{
    if(m_bIsInitialized)
    {
        PrintLog("Logger is already initialized", LogVerbosity::Warning, location);
        return;
    }

    m_LogVerbosity = verbosity;


    CreateLogFile(gameName);

    // Should be done last, since it's only initialized after everything succeeded, and nothing was thrown 
    m_bIsInitialized = true;
}

void Logger::LogCustom(const std::string& message, const std::string& prefix, const Color& color,
                       const bool bPrintToFile,
                       const std::source_location& location)
{
    if(!m_bIsInitialized)
    {
        return;
    }

    if(m_LogVerbosity != LogVerbosity::None)
    {
        PrintLog(message, prefix, color, location);
    }

    if(bPrintToFile)
    {
        PrintToLogFile(message, prefix, location);
    }
}

void Logger::LogFatal(const std::string& message, const bool bPrintToFile, const std::source_location& location)
{
    if(!m_bIsInitialized)
    {
        return;
    }

    constexpr auto verbosity = LogVerbosity::Fatal;
    if(m_LogVerbosity >= verbosity)
    {
        PrintLog(message, verbosity, location);
    }

    if(bPrintToFile)
    {
        PrintToLogFile(message, verbosity, location);
    }
}


void Logger::LogError(const std::string& message, const bool bPrintToFile, const std::source_location& location)
{
    if(!m_bIsInitialized)
    {
        return;
    }

    constexpr auto verbosity = LogVerbosity::Error;
    if(m_LogVerbosity >= verbosity)
    {
        PrintLog(message, verbosity, location);
    }

    if(bPrintToFile)
    {
        PrintToLogFile(message, verbosity, location);
    }
}

void Logger::LogWarning(const std::string& message, bool bPrintToFile, const std::source_location& location)
{
    if(!m_bIsInitialized)
    {
        return;
    }

    constexpr auto verbosity = LogVerbosity::Warning;
    if(m_LogVerbosity >= verbosity)
    {
        PrintLog(message, verbosity, location);
    }

    if(bPrintToFile)
    {
        PrintToLogFile(message, verbosity, location);
    }
}

void Logger::LogSuccess(const std::string& message, bool bPrintToFile, const std::source_location& location)
{
    if(!m_bIsInitialized)
    {
        return;
    }

    constexpr auto verbosity = LogVerbosity::Success;
    if(m_LogVerbosity >= verbosity)
    {
        PrintLog(message, verbosity, location);
    }

    if(bPrintToFile)
    {
        PrintToLogFile(message, verbosity, location);
    }
}

void Logger::LogNormal(const std::string& message, bool bPrintToFile, const std::source_location& location)
{
    if(!m_bIsInitialized)
    {
        return;
    }

    constexpr auto verbosity = LogVerbosity::Normal;
    if(m_LogVerbosity >= verbosity)
    {
        PrintLog(message, verbosity, location);
    }

    if(bPrintToFile)
    {
        PrintToLogFile(message, verbosity, location);
    }
}

void Logger::LogVerbose(const std::string& message, bool bPrintToFile, const std::source_location& location)
{
    if(!m_bIsInitialized)
    {
        return;
    }

    constexpr auto verbosity = LogVerbosity::Verbose;
    if(m_LogVerbosity >= verbosity)
    {
        PrintLog(message, verbosity, location);
    }

    if(bPrintToFile)
    {
        PrintToLogFile(message, verbosity, location);
    }
}

void Logger::LogVeryVerbose(const std::string& message, bool bPrintToFile, const std::source_location& location)
{
    if(!m_bIsInitialized)
    {
        return;
    }

    constexpr LogVerbosity verbosity = LogVerbosity::VeryVerbose;
    if(m_LogVerbosity >= verbosity)
    {
        PrintLog(message, verbosity, location);
    }

    if(bPrintToFile)
    {
        PrintToLogFile(message, verbosity, location);
    }
}

Color Logger::GetVerbosityColor(const LogVerbosity verbosity)
{
    if(!m_bIsInitialized)
    {
        return m_LoggerErrorColor;
    }

    if(!m_VerbosityData.contains(verbosity))
    {
        const std::string errorMessage = "VerbosityData doesn't contain the specified verbosity";
        PrintLog(errorMessage, m_LoggerErrorPrefix, m_LoggerErrorColor, std::source_location::current());
        PrintToLogFile(errorMessage, m_LoggerErrorPrefix, std::source_location::current());

        return m_LoggerErrorColor;
    }

    const auto verbosityDataIt = m_VerbosityData.find(verbosity);
    if(verbosityDataIt == m_VerbosityData.end())
    {
        const std::string errorMessage = "Failed to find verbosity color in verbosityData Element";
        PrintLog(errorMessage, m_LoggerErrorPrefix, m_LoggerErrorColor, std::source_location::current());
        PrintToLogFile(errorMessage, m_LoggerErrorPrefix, std::source_location::current());

        return m_LoggerErrorColor;
    }

    auto& [color, _] = verbosityDataIt->second;
    return color;
}

std::string_view Logger::GetVerbosityPrefix(const LogVerbosity verbosity)
{
    if(!m_bIsInitialized)
    {
        return "LOGGER_NOT_INITIALIZED";
    }

    if(!m_VerbosityData.contains(verbosity))
    {
        const std::string errorMessage = "VerbosityData doesn't contain the specified verbosity";
        PrintLog(errorMessage, m_LoggerErrorPrefix, m_LoggerErrorColor, std::source_location::current());
        PrintToLogFile(errorMessage, m_LoggerErrorPrefix, std::source_location::current());

        return m_LoggerErrorPrefix;
    }

    const auto verbosityDataIt = m_VerbosityData.find(verbosity);
    if(verbosityDataIt == m_VerbosityData.end())
    {
        const std::string errorMessage = "Failed to find verbosity prefix in verbosityData Element";
        PrintLog(errorMessage, m_LoggerErrorPrefix, m_LoggerErrorColor, std::source_location::current());
        PrintToLogFile(errorMessage, m_LoggerErrorPrefix, std::source_location());

        return m_LoggerErrorPrefix;
    }

    auto& [_, prefix] = verbosityDataIt->second;
    return prefix;
}

void Logger::SetConsoleColor(const Color& color)
{
    if(!m_bIsInitialized)
    {
        return;
    }

    ForceSetConsoleColor(color);
}

Color Logger::GetLogColor()
{
    return m_LogColor;
}

void Logger::SetLogColor(const Color& color)
{
    m_LogColor = color;
}

LogVerbosity Logger::GetLogVerbosity()
{
    return m_LogVerbosity;
}

void Logger::DebugPrintAllColors()
{
    LogCustom("Testing Colors", "CUSTOM", Color::White);
    LogCustom("Testing Colors", "CUSTOM", Color::Black);
    LogCustom("Testing Colors", "CUSTOM", Color::DarkRed, false);
    LogCustom("Testing Colors", "CUSTOM", Color::Red);
    LogCustom("Testing Colors", "CUSTOM", Color::Green, false);
    LogCustom("Testing Colors", "CUSTOM", Color::Lime);
    LogCustom("Testing Colors", "CUSTOM", Color::LightGreen, false);
    LogCustom("Testing Colors", "CUSTOM", Color::DarkGreen);
    LogCustom("Testing Colors", "CUSTOM", Color::Blue, false);
    LogCustom("Testing Colors", "CUSTOM", Color::Yellow);
    LogCustom("Testing Colors", "CUSTOM", Color::Orange, false);
    LogCustom("Testing Colors", "CUSTOM", Color::Magenta);
    LogCustom("Testing Colors", "CUSTOM", Color::Cyan, false);
    LogCustom("Testing Colors", "CUSTOM", Color::Purple);
    LogCustom("Testing Colors", "CUSTOM", Color::Gray, false);
    LogCustom("Testing Colors", "CUSTOM", Color::DarkGray);
    LogCustom("Testing Colors", "CUSTOM", Color::Transparent, false);
}


void Logger::DebugPrintAllVerbosity()
{
    LogFatal("Testing Fatal");
    LogError("Testing Error");
    LogWarning("Testing Warning");
    LogSuccess("Testing Success");
    LogNormal("Testing Normal");
    LogVerbose("Testing Verbose");
    LogVeryVerbose("Testing VeryVerbose");
}

std::string Logger::SanitizeFunctionNameSignature(std::string functionName)
{
    #ifdef _MSC_VER

    constexpr std::array<std::string_view, 5> msvcCallingConventions =
    {
        "__cdecl",
        "__stdcall",
        "__fastcall",
        "__thiscall",
        "__vectorcall"
    };

    for(auto msvcCallingConvention : msvcCallingConventions)
    {
        functionName = Utils::ReplaceText(functionName, msvcCallingConvention, "");
    }

    if(m_bRemoveLogFunctionParameters)
    {
        // Match from the first '(' to the last ')', i.e. the whole parameter list.
        // The optional leading group keeps "operator()" intact.
        static const std::regex paramsRegex{ R"((operator\(\))?\(.*\))" };

        functionName = std::regex_replace(functionName, paramsRegex, "$1()");
    }

    return functionName;

    #else

    return functionName;
    #endif
}

void Logger::ForceSetConsoleColor([[maybe_unused]] const Color& color)
{
    #ifndef __EMSCRIPTEN__
    const int r = static_cast<int>(color.R * 255);
    const int g = static_cast<int>(color.G * 255);
    const int b = static_cast<int>(color.B * 255);

    std::print("\033[38;2;{};{};{}m", r, g, b);
    #endif
}

void Logger::PrintLog(const std::string& message, const LogVerbosity verbosity, const std::source_location& location)
{
    const std::string_view prefix = GetVerbosityPrefix(verbosity);
    const Color color             = GetVerbosityColor(verbosity);

    PrintLog(message, prefix, color, location);
}

void Logger::PrintLog(const std::string& message, const std::string_view& prefix, const Color& color,
                      const std::source_location& location)
{
    ForceSetConsoleColor(color);
    std::println("{:<20}{:<50} {:<10} {}",
                 std::format("[{}]", prefix),
                 SanitizeFunctionNameSignature(location.function_name()),
                 std::format("Line {}:", location.line()),
                 message);
    ForceSetConsoleColor(m_LogColor);
}

void Logger::PrintToLogFile(const std::string& message, const LogVerbosity verbosity,
                            const std::source_location& location)
{
    const std::string_view prefix = GetVerbosityPrefix(verbosity);
    PrintToLogFile(message, prefix, location);
}

void Logger::PrintToLogFile(const std::string& message, const std::string_view& prefix,
                            const std::source_location& location)
{
    if(!std::filesystem::exists(m_LogFileDirectory / m_LogFileName))
    {
        PrintLog("LogFile does not exist after: " + (m_LogFileDirectory / m_LogFileName).string(), LogVerbosity::Error,
                 std::source_location::current());
        return;
    }


    std::ofstream logFile(m_LogFileDirectory / m_LogFileName, std::ios::app);
    if(!logFile.is_open())
    {
        PrintLog("File Exists, but file couldn't be opened for some reason", LogVerbosity::Error,
                 std::source_location::current());
        return;
    }

    const Time::TimeFormat currentTimeFormat = Time::TimePoint::GetLocalTime().GetLocalTimeFormat();
    const std::string localTimeString        = std::format("[{:02}:{:02}:{:02}]",
                                                    currentTimeFormat.Hour,
                                                    currentTimeFormat.Minute,
                                                    currentTimeFormat.Second
    );

    const std::string logMessage = std::format("{:<20}{:<50} {:<10} {}",
                                               std::format("[{}]", prefix),
                                               SanitizeFunctionNameSignature(location.function_name()),
                                               std::format("Line {}:", location.line()),
                                               message);


    logFile << std::format("{} {}\n", localTimeString, logMessage);
}

void Logger::CreateLogFile(const std::string& gameName)
{
    // Log + GameName + ISO 8601 (standard time format)
    // e.g. "Log_GameName-yyyy.mm.dd-Thh.mm.ss.txt", 
    // The ISO 8601 Time format Thh:mm:ss cannot be used because ':' is not allowed on Windows, so '-' is used instead

    const Time::TimeFormat currentTimeFormat = Time::TimePoint::GetLocalTime().GetLocalTimeFormat();
    const std::string logFileTimeFormat      = std::format("{:04}.{:02}.{:02}-T{:02}.{:02}.{:02}",
                                                      currentTimeFormat.Year,
                                                      currentTimeFormat.Month,
                                                      currentTimeFormat.Day,
                                                      currentTimeFormat.Hour,
                                                      currentTimeFormat.Minute,
                                                      currentTimeFormat.Second
    );


    m_LogFileName = std::format("Log_{}-{}.txt",
                                gameName,
                                logFileTimeFormat
    );

    // Create log file directory, if not already existing
    std::filesystem::create_directories(m_LogFileDirectory);

    const std::filesystem::path logPath{ m_LogFileDirectory / m_LogFileName };
    std::ofstream logFile(logPath);
    if(!logFile.is_open())
    {
        PrintLog("Failed to create log file, path: " + logPath.string(), LogVerbosity::Error,
                 std::source_location::current());
        return;
    }

    LogVerbose(std::format("Created Log File: {}", m_LogFileName));
}
