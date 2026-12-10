#pragma once

#include <string_view>

#include <glm/glm.hpp>

#include "Graphs/Node.hpp"


namespace bae
{
    namespace Random
    {
        // TODO: Fix random number generation by using mt19937 & high precision clock
        // TODO: Use LibSodium instead, it's really random, while mt19937 isn't
        [[nodiscard]] int GetRandomBool();

        [[nodiscard]] int GetRandomNumber();

        [[nodiscard]] int GetRandomInt(int min, int max);

        [[nodiscard]] float GetRandomFloat(float min, float max);
    }

    // This is the real original SDBM function
    // Not to be confused with the 'faster' version of the algorithm
    constexpr unsigned int HashSDBM(std::string_view stringView, unsigned int hash = 0);

    namespace Graphs
    {
        constexpr std::vector<glm::vec2> ConvertNodesToPositions(const std::vector<Node*>& pathNodes);
    }
}


constexpr unsigned int bae::HashSDBM(const std::string_view stringView, const unsigned int hash)
{
    if(stringView.empty())
    {
        return hash;
    }

    return HashSDBM(stringView.substr(1), hash * 65599u + static_cast<unsigned char>(stringView[0]));
}


constexpr std::vector<glm::vec2> bae::Graphs::ConvertNodesToPositions(const std::vector<Node*>& pathNodes)
{
    {
        std::vector<glm::vec2> pathPositions;
        pathPositions.reserve(pathNodes.size());

        for(const Node* node : pathNodes)
        {
            if(!node || !node->IsValid())
            {
                return pathPositions;
            }

            pathPositions.push_back(node->m_Position);
        }

        return pathPositions;
    }
}
