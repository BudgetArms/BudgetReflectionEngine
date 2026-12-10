#include "Timer.hpp"

#include "Singletons/GameTime.hpp"


using namespace bae;


Timer::Timer(const float duration) :
    m_Duration{ duration }
{
}

void Timer::Update()
{
    if(IsFinished())
    {
        return;
    }

    const float deltaTime = GameTime::GetInstance().GetDeltaTime();
    m_ElapsedTime         += deltaTime;
}

void Timer::Reset()
{
    m_ElapsedTime = 0;
}

bool Timer::IsFinished() const
{
    return m_ElapsedTime >= m_Duration;
}

float Timer::GetElapsedTime() const
{
    return m_ElapsedTime;
}

float Timer::GetRemainingTime() const
{
    return m_Duration - m_ElapsedTime;
}
