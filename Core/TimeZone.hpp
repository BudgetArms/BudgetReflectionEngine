#pragma once

#include <chrono>
#include <string_view>


namespace bae::Time
{
    /*
     * The TimeZone or TimePoint cannot print to the log file, the log file uses the TimePoint/TimeZone to get 
     * the current time, it will take use the classes to get the current time; This creates a recursive loop.
     *
     * This can be avoided by having a boolean (bUseTimestampsInLogFile) in Logger to disable/enable timestamps.
     * Results: Every log inside both classes is still being printed to the log file, but without the timestamps.
     */
    class TimeZone
    {
    public:
        explicit TimeZone(std::string_view timeZoneString);

        [[nodiscard]] const std::chrono::time_zone* GetTimeZone() const;
        [[nodiscard]] std::string_view GetName() const;

        [[nodiscard]] bool IsUTC() const;


        static constexpr std::string_view m_UTCTimeZoneString{ "UTC" };

    private:
        const std::chrono::time_zone* m_TimeZone{};
    };
}
