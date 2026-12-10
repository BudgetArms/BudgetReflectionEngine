#pragma once


namespace bae
{
    class Timer
    {
    public:
        explicit Timer(float duration);
        virtual ~Timer() = default;

        virtual void Update();

        virtual void Reset();

        [[nodiscard]] bool IsFinished() const;

        [[nodiscard]] float GetElapsedTime() const;
        [[nodiscard]] float GetRemainingTime() const;

    private:
        const float m_Duration;
        float m_ElapsedTime{};
    };
}
