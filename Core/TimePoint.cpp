#include "TimePoint.hpp"

#include <format>

#include "Core/TimeZone.hpp"


using namespace bae;


Time::TimePoint::TimePoint(const TimeZone timeZone, const Clock::time_point time) :
    m_TimeZone{ timeZone },
    m_Time{ timeZone.GetTimeZone(), time }
{
}

void Time::TimePoint::ChangeTimeZone(const TimeZone& timeZone)
{
    m_TimeZone = timeZone;

    m_Time = InternalTime
    {
        m_TimeZone.GetTimeZone(),
        m_Time.get_sys_time()
    };
}


Time::TimePoint Time::TimePoint::GetUTCTime()
{
    return TimePoint
    {
        TimeZone(TimeZone::m_UTCTimeZoneString),
        Clock::now()
    };
}

Time::TimePoint Time::TimePoint::GetLocalTime()
{
    return TimePoint
    {
        TimeZone(std::chrono::current_zone()->name()),
        Clock::now()
    };
}

bool Time::TimePoint::IsSameUTCDay(const TimePoint& timePointA, const TimePoint& timePointB)
{
    const auto daysTimePointA = std::chrono::floor<std::chrono::days>(timePointA.m_Time.get_sys_time());
    const auto daysTimePointB = std::chrono::floor<std::chrono::days>(timePointB.m_Time.get_sys_time());

    return daysTimePointA == daysTimePointB;
}

bool Time::TimePoint::IsSameLocalDay(const TimePoint& timePointA, const TimePoint& timePointB)
{
    const auto localDaysTimePointA = std::chrono::floor<std::chrono::days>(timePointA.m_Time.get_local_time());
    const auto localDaysTimePointB = std::chrono::floor<std::chrono::days>(timePointB.m_Time.get_local_time());

    return localDaysTimePointA == localDaysTimePointB;
}

Time::TimeZone Time::TimePoint::GetTimeZone() const
{
    return m_TimeZone;
}

Time::TimeFormat Time::TimePoint::GetUTCTimeFormat() const
{
    return ConvertTimeToTimeFormat(m_Time.get_sys_time());
}

Time::TimeFormat Time::TimePoint::GetLocalTimeFormat() const
{
    return ConvertTimeToTimeFormat(m_Time.get_local_time());
}

Time::TimePoint Time::TimePoint::ConvertToUTCTimePoint() const
{
    return TimePoint
    {
        TimeZone(TimeZone::m_UTCTimeZoneString),
        m_Time.get_sys_time()
    };
}

Time::TimePoint Time::TimePoint::ConvertToLocalTimePoint() const
{
    return TimePoint
    {
        TimeZone(std::chrono::current_zone()->name()),
        m_Time.get_sys_time()
    };
}

bool Time::TimePoint::IsUTCTimeZone() const
{
    return m_TimeZone.IsUTC();
}

std::string Time::TimePoint::ToString() const
{
    return std::format("{:%F %T}", m_Time.get_local_time());
}
