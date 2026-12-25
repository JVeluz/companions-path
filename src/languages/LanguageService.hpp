#pragma once

#include <string>

#include "domain/Config.hpp"

#include "ports/LanguageRepository.hpp"

namespace CompanionsPath
{
    class LanguageService
    {
    private:
        struct Dependencies
        {
            Config& config;
            LanguageRepository& repository;
        };
        
        Dependencies _deps;
        
    public:
        explicit LanguageService(Dependencies deps)
            : _deps(deps)
        {}

        std::string get(std::string key) {
            return _deps.repository.get(_deps.config.language, key);
        }
    };
}