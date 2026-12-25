#pragma once

#include <string>

namespace CompanionsPath
{
    class LanguageRepository
    {
    public:
        virtual std::string get(std::string language, std::string key) const = 0;
    };
}