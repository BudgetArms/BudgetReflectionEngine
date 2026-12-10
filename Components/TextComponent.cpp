#include "TextComponent.hpp"

// used for std::terminate
#include <exception>

#include <SDL3_ttf/SDL_ttf.h>

#include "Core/HelperFunctions.hpp"
#include "Core/Logger.hpp"
#include "Core/Renderer.hpp"
#include "Managers/ResourceManager.hpp"
#include "Wrappers/Font.hpp"
#include "Wrappers/Texture2D.hpp"


using namespace bae;


TextComponent::TextComponent(GameObject& owner, const std::string& text, std::shared_ptr<Font> font,
                             const Color& color) :
    Component{ owner },
    m_Text{ text },
    m_Color{ color }
{
    if(!font)
    {
        font = ResourceManager::GetInstance().LoadFont(m_DefaultFontPath, static_cast<uint8_t>(m_DefaultFontSize));
    }

    m_Font = std::move(font);
}

TextComponent::~TextComponent() = default;


void TextComponent::Update()
{
    if(m_NeedsUpdate)
    {
        SDL_Surface* const surf = TTF_RenderText_Blended(m_Font->GetFont(), m_Text.c_str(), m_Text.length(),
                                                         m_Color.GetSDLColor());
        if(!surf)
        {
            Logger::LogFatal("Failed to create surface, Error: " + std::string(SDL_GetError()));
            std::terminate();
        }

        auto texture = SDL_CreateTextureFromSurface(Renderer::GetInstance().GetSDLRenderer(), surf);
        if(!texture)
        {
            Logger::LogFatal("Failed to create texture from surface, Error: " + std::string(SDL_GetError()));
            std::terminate();
        }

        SDL_DestroySurface(surf);
        m_TextTexture = std::make_unique<Texture2D>(texture);

        m_NeedsUpdate = false;
    }
}

void TextComponent::Render() const
{
    if(m_TextTexture)
    {
        const glm::vec2& pos   = m_Owner->GetWorldLocation();
        const float& rotation  = m_Owner->GetWorldRotation();
        const glm::vec2& scale = m_Owner->GetWorldScale();
        Renderer::GetInstance().RenderTexture(*m_TextTexture, m_bIsCenteredAtPosition, pos, rotation, scale);
    }
}


std::string TextComponent::GetText()
{
    if(m_NeedsUpdate)
    {
        Update();
    }

    return m_Text;
}

void TextComponent::SetText(const std::string& text)
{
    m_Text        = text;
    m_NeedsUpdate = true;
}


Color TextComponent::GetColor()
{
    if(m_NeedsUpdate)
    {
        Update();
    }

    return m_Color;
}

void TextComponent::SetColor(const Color& color)
{
    m_Color       = color;
    m_NeedsUpdate = true;
}


void TextComponent::SetFont(std::shared_ptr<Font> font)
{
    m_Font        = std::move(font);
    m_NeedsUpdate = true;
}
