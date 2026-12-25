#pragma once

#include "domain/Config.hpp"

namespace CompanionsPath
{
    class ConfigRepository
    {
    public:
        virtual Config load() const = 0;
        virtual void save(Config config) const = 0;
    };
}