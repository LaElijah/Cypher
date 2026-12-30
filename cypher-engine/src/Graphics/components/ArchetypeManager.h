#ifndef ARCHETYPE_MANAGER_H
#define ARCHETYPE_MANAGER_H

#include <typeindex>
#include <unordered_map>

#include "Archetype.h"
#include "../tools/Iterators.h"
#include "../tools/Primitives.h"

namespace Graphics {
template <typename>
using VoidPtr = std::shared_ptr<void>;

class ArchetypeManager {
public:
    ObjectInfo getEntityComponentTypes(Entity entity)
    {
        return ENTITY_TYPES.at(entity);
    }
    template <typename T>
    T& get(Entity entity)
    {
        return ARCHETYPES.at(ENTITY_TYPES.at(entity).getID())
            ->template get<T>(entity);
    }

    template <typename... T>
    PackIterator<T...> getAllContainingMulti()
    {
        using DataTuple = std::tuple<VoidPtr<T>...>;

        std::vector<DataTuple> data;
        std::vector<unsigned int> sizes;

        for (auto& [id, archetype] : ARCHETYPES) {
            // Keep only archetypes that contain every requested type
            bool containsAll = (archetype->getInfo().template contains<T>() && ...);
            if (!containsAll)
                continue;

            sizes.push_back(archetype->getSize());
            data.push_back(std::make_tuple(
                archetype->template getData<T>()... // one ptr per type, packed
                ));
        }

        return PackIterator<T...>(std::move(data), std::move(sizes));
    }

    template <typename T>
    ContainerIterator<T> getAll()
    {
        return ARCHETYPES[ObjectInfo::getType<T>()]
            ->template getIterator<T>();
    }

    template <typename T>
    WideIterator<T> getAllContaining()
    {
        ObjectInfo info;
        info.add<T>();

        std::vector<std::shared_ptr<void>> pointers;
        std::vector<unsigned int> sizes;

        for (std::pair<OBJECT_ID, std::shared_ptr<Archetype>>
                 pair : ARCHETYPES) {
            auto archetype = pair.second;
            unsigned int size = archetype->getSize();
            if (archetype->getInfo().contains<T>()) {
                sizes.push_back(size);
                pointers.push_back(archetype->template getData<T>());
            }
        }

        return WideIterator<T>(pointers, sizes);
    }

    template <typename T>
    bool add(Entity entity, T component)
    {
        if (!ENTITY_TYPES.count(entity))
            ENTITY_TYPES[entity] = ObjectInfo();

        ObjectInfo& entityInfo = ENTITY_TYPES[entity];
        ObjectInfo archetypeInfo(entityInfo);
        archetypeInfo.add<T>();

        int index;

        OBJECT_ID entityID = entityInfo.getID();
        OBJECT_ID archetypeID = archetypeInfo.getID();

        if (archetypeID != entityID && ARCHETYPES.count(archetypeID) == 0)
            ARCHETYPES.emplace(archetypeID,
                std::make_shared<Archetype>(archetypeInfo));

        if (!entityInfo.contains(std::type_index(typeid(T)).name())) {
            if (!entityInfo.isZero()) // is this a new entity?
            {
                // Cleanup
                std::vector<std::byte>* byteVector = new std::vector<std::byte>(); // storage for component copy

                for (std::string type : entityInfo.getTypes()) {
                    // Grab each component and store in byte vector
                    ARCHETYPES[entityID]->getVoid(byteVector, type,
                        ObjectInfo::getSize(type),
                        ARCHETYPES[entityID]->getIndex(entity));

                    // Store void data into archetype container
                    index = ARCHETYPES[archetypeID]->addVoid(entity, byteVector, type);

                    // Clear the vector
                    byteVector->clear();
                }
                delete byteVector;
                // Done with cleanup

                ARCHETYPES[entityID]->remove(entity, ENTITY_TYPES[entity]);

                ARCHETYPES[entityID]->linkAdd(archetypeID, ARCHETYPES[archetypeID]);

                ARCHETYPES[archetypeID]->linkRemove(entityID, ARCHETYPES[entityID]);
            }

            ARCHETYPES[archetypeID]->add(entity, component);

            entityInfo.add<T>();
        } else {
            ARCHETYPES[archetypeID]->replace(entity, component);
        }
        return index;
    };

    template <typename T>
    bool remove(Entity entity)
    {
        if (!ENTITY_TYPES.count(entity))
            return false;

        ObjectInfo& entityInfo = ENTITY_TYPES[entity];
        ObjectInfo archetypeInfo(entityInfo);
        archetypeInfo.remove<T>();

        OBJECT_ID entityID = entityInfo.getID();
        OBJECT_ID archetypeID = archetypeInfo.getID();

        std::string removedType = std::type_index(typeid(T)).name();

        if (archetypeInfo.isZero() && !entityInfo.isZero()) {
            // ARCHETYPES[entityID]->remove(entity, ENTITY_TYPES[entity]);
            ARCHETYPES[entityID]->remove(entity, entityInfo);
            entityInfo.remove<T>();
            return false;
        }

        if (archetypeInfo.getID() != entityInfo.getID() && ARCHETYPES.count(archetypeID) == 0)
            ARCHETYPES.emplace(archetypeID,
                std::make_shared<Archetype>(archetypeInfo));

        if (!entityInfo.isZero()) // does entity have component(s)
        {
            std::vector<std::byte>* byteVector = new std::vector<std::byte>(); // storage for component copy

            for (std::string type : entityInfo.getTypes()) {
                if (type != removedType) {
                    // Grab each component and store in byte vector
                    ARCHETYPES[entityID]->getVoid(byteVector, type,
                        ObjectInfo::getSize(type),
                        ARCHETYPES[entityID]->getIndex(entity));

                    // Store void data into archetype container
                    ARCHETYPES[archetypeID]->addVoid(entity, byteVector, type);

                    // Clear the vector
                    byteVector->clear();
                }
            } // for each end

            delete byteVector;

            ARCHETYPES[entityID]->remove(entity, ENTITY_TYPES[entity]);

            ARCHETYPES[archetypeID]->linkAdd(entityID, ARCHETYPES[entityID]);

            ARCHETYPES[entityID]->linkRemove(archetypeID, ARCHETYPES[archetypeID]);
        } else
            return false;

        entityInfo.remove<T>();
        return true;
    }

    void trash(Entity entity)
    {
        ObjectInfo& entityInfo = ENTITY_TYPES[entity];
        ARCHETYPES[entityInfo.getID()]->remove(entity, entityInfo);
    }

private:
    static inline std::unordered_map<OBJECT_ID,
        std::shared_ptr<Archetype>>
        ARCHETYPES;
    static inline std::unordered_map<Entity, ObjectInfo>
        ENTITY_TYPES;
};
} // namespace Graphics
#endif
