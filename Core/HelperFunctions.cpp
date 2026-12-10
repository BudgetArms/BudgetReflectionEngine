#include "HelperFunctions.hpp"


using namespace bae;


int Random::GetRandomBool()
{
    static bool bSeeded = false;
    if(!bSeeded)
    {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        bSeeded = true;
    }

    return std::rand() % 2;
}

int Random::GetRandomNumber()
{
    static bool bSeeded = false;
    if(!bSeeded)
    {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        bSeeded = true;
    }

    return std::rand();
}

int Random::GetRandomInt(const int min, const int max)
{
    static bool bSeeded = false;
    if(!bSeeded)
    {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        bSeeded = true;
    }

    return min + std::rand() % (max - min + 1);
}

float Random::GetRandomFloat(const float min, const float max)
{
    static bool bSeeded = false;
    if(!bSeeded)
    {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        bSeeded = true;
    }

    return min + static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX) * (max - min);
}
