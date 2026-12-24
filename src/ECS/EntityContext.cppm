module;

#include "entt/entity/registry.hpp"

export module EntityContext;

import std;

export namespace ikk
{
    struct EntityStorage
    {
        using ID = std::uint64_t;
        using Registry = entt::basic_registry<ID>;

        ID id{entt::null};
        std::shared_ptr<Registry> registry{nullptr};
    };

    struct EntityCreationKey
    {
        std::shared_ptr<EntityStorage::Registry> registry{nullptr};
    };
}