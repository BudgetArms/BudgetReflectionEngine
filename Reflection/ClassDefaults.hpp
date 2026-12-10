#pragma once

#include <meta>
#include <ranges>


namespace bae::Reflection
{
    template<typename T>
    struct ClassDefaults
    {
        struct Values;

        consteval
        {
            constexpr auto ctx = std::meta::access_context::unchecked();
            std::vector<std::meta::info> members;

            for(auto member : std::meta::nonstatic_data_members_of(^^T, ctx))
            {
                members.push_back(
                    std::meta::data_member_spec(
                        std::meta::type_of(member),
                        {
                            .name = std::meta::identifier_of(member)
                        }
                    )
                );
            }

            std::meta::define_aggregate(^^Values, members);

        }

        static Values CreateDefaults()
        {
            T source{};
            Values result{};

            constexpr auto ctx = std::meta::access_context::unchecked();

            constexpr auto sourceMembers  = std::define_static_array(std::meta::nonstatic_data_members_of(^^T, ctx));
            constexpr auto defaultMembers = std::define_static_array(
                std::meta::nonstatic_data_members_of(^^Values, ctx));

            template for (constexpr auto i : std::views::iota(std::size_t{ 0 }, sourceMembers.size()))
            {
                result.[:defaultMembers[i]:] = source.[:sourceMembers[i]:];
            }

            return result;
        }


        inline static Values Defaults = CreateDefaults();
    };
}
