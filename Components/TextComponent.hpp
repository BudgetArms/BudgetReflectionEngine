#pragma once

#include <memory>
#include <string>

#include "Components/Component.hpp"
#include "Core/GameObject.hpp"
#include "Core/Utils.hpp"


namespace bae
{
    class Font;
    class Texture2D;

    class TextComponent : public Component
    {
    public:
        TextComponent(GameObject& owner, const std::string& text,
                      std::shared_ptr<Font> font = nullptr, const Color& color = Color::White);
        ~TextComponent() override;

        TextComponent(const TextComponent&)            = delete;
        TextComponent(TextComponent&&)                 = delete;
        TextComponent& operator=(const TextComponent&) = delete;
        TextComponent& operator=(TextComponent&&)      = delete;


        void Update() override;
        void Render() const override;

        std::string GetText();
        void SetText(const std::string& text);

        Color GetColor();
        void SetColor(const Color& color);

        [[nodiscard]] Font* GetFont() const { return m_Font.get(); }
        void SetFont(std::shared_ptr<Font> font);


        bool m_bIsCenteredAtPosition{ false };
        
        inline static std::string m_DefaultFontPath{ "Fonts/Lingua.otf" };
        inline static int m_DefaultFontSize{ 36 };

    private:
        bool m_NeedsUpdate{ true };
        std::string m_Text;
        Color m_Color;
        std::shared_ptr<Font> m_Font{};

    protected:
        std::unique_ptr<Texture2D> m_TextTexture{};
    };
}
