#pragma once

#include "domain/Config.hpp"
#include "ports/ConfigRepository.hpp"

namespace CompanionsPath
{
    class ConfigService
    {
    private:
        struct Dependencies
        {
            Config& config;
            ConfigRepository& repository;
        };
        
        Dependencies _deps;
        
    public:
        explicit ConfigService(Dependencies deps)
            : _deps(deps)
        {}

        void load()
        {
            _deps.config = _deps.repository.load();
        }

        void save(Config config)
        {
            _deps.repository.save(config);
        }
    };
}