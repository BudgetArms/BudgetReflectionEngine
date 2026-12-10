#include "TimeZone.hpp"

#include <string>

#include "Core/Logger.hpp"


using namespace bae;


Time::TimeZone::TimeZone(const std::string_view timeZoneString)
{
    try
    {
        m_TimeZone = std::chrono::locate_zone(std::string(timeZoneString));
        Logger::LogVeryVerbose("Set Timezone with TimeZoneString: " + std::string(timeZoneString), false);
    }
    catch(const std::exception&)
    {
        if(timeZoneString == m_UTCTimeZoneString)
        {
            Logger::LogFatal("Failed to Set TimeZone UTC", false);
            std::terminate();
        }

        Logger::LogError("Failed to get TimeZone from string: " + std::string(timeZoneString), false);
        Logger::LogError("Trying to get UTC timezone instead", false);

        try
        {
            m_TimeZone = std::chrono::locate_zone(std::string(m_UTCTimeZoneString));
            Logger::LogSuccess("Successfully Recovered And Timezone to UTC", false);
        }
        catch(const std::exception&)
        {
            Logger::LogFatal("Failed to get UTC TimeZone", false);
            std::terminate();
        }
    }
}

const std::chrono::time_zone* Time::TimeZone::GetTimeZone() const
{
    return m_TimeZone;
}

std::string_view Time::TimeZone::GetName() const
{
    return m_TimeZone->name();
}

bool Time::TimeZone::IsUTC() const
{
    return m_TimeZone->name() == m_UTCTimeZoneString;
}
