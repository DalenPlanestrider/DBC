#include "dbc/container/ecs.h"
#include "dbc/core/string.h"
#include "dbc/core/log.h"

static void dbc_ecsArrDestroyComponent(DBCECSArray* array, DBCEntity entity) {
    if (array->count == 0) { return; }

    DBCEntity expectedID = DBC_ECS_GET_ENTITY_ID(entity);
    DBCEntity expectedGen = DBC_ECS_GET_ENTITY_GEN(entity);

    DBCECSSparseMap* map = &array->sparse[expectedID];

    if (map->entity == DBC_ECS_INVALID_ENTITY){ return; }

    DBCEntity actualID = DBC_ECS_GET_ENTITY_ID(map->entity);
    DBCEntity actualGen = DBC_ECS_GET_ENTITY_GEN(map->entity);

    if (actualID != expectedID || actualGen != expectedGen) { return; }


    uint8_t* components = array->components;

    // Swap this one with the end
    uint8_t* thisComponent = components + (map->index * array->typeSize);
    uint8_t* lastComponent = components + ((array->count - 1) * array->typeSize);

    memcpy(thisComponent, lastComponent, array->typeSize);

    DBCEntity lastEntity = array->entityIDs[array->count - 1];
    array->entityIDs[map->index] = lastEntity;

    DBCECSSparseMap* lastMap = &array->sparse[DBC_ECS_GET_ENTITY_ID(lastEntity)];
    lastMap->index = map->index;

    // Destroy
    map->entity = DBC_ECS_INVALID_ENTITY;
    map->index = 0;
    array->count--;
}


ErrorCode dbc_ecsInit(DBCECS* ecs, DBCAllocator* nullable allocator) {
    memset(ecs, 0, sizeof(*ecs));
    ecs->a = allocator ? allocator : dbc_globalAllocator();
    ecs->nextEntity = 1;
    return ERR_SUCCESS;
}

void dbc_ecsDeinit(DBCECS* ecs) {
    for(size_t i = 0; i < ecs->arrayCount; i++) {
        DBCECSArray* array = &ecs->arrays[i];

        dbc_free(ecs->a, array->components);
        dbc_free(ecs->a, array->sparse);
        dbc_free(ecs->a, array->entityIDs);

        memset(array, 0, sizeof(*array));
    }

    dbc_free(ecs->a, ecs->arrays);
    dbc_free(ecs->a, ecs->entityPool);
    memset(ecs, 0, sizeof(*ecs));
}

DBCComponentType __dbc_ecsRegisterType(DBCECS* ecs, size_t typeSize, const char* typeName) {
    if (ecs->arrayCount >= ecs->arrayCap) {
        size_t tgt = ecs->arrayCap == 0 ? 10 : ecs->arrayCap * 2;
        void* newm = dbc_allocOrResize(
            ecs->a,
            ecs->arrays,
            ecs->arrayCap * sizeof(*ecs->arrays),
            tgt * sizeof(*ecs->arrays)
        );

        if (!newm) {
            ecs->code = ERR_ALLOC_FAIL;
            return DBC_ECS_INVALID_COMPONENT_TYPE;
        }

        ecs->arrays = newm;
        ecs->arrayCap = tgt;
    }

    DBCComponentType componentType = ecs->arrayCount++;
    DBCECSArray* newArr = &ecs->arrays[componentType];

    *newArr = (DBCECSArray){
        .typeSize = typeSize,
    };

    dbc_strncpyC(newArr->typeName, typeName, sizeof(newArr->typeName));
    return componentType + 1;
}

DBCComponentType dbc_ecsComponentTypeByName(DBCECS* ecs, const char* name) {
    for(size_t i = 0; i < ecs->arrayCount; i++) {
        if (dbc_strequalCToC(name, ecs->arrays[i].typeName)) {
            return i + 1;
        }
    }

    return DBC_ECS_INVALID_COMPONENT_TYPE;
}

DBCEntity dbc_ecsEntityCreate(DBCECS* ecs) {
    if (ecs->entityPoolCount > 0) {
        DBCEntity retval = ecs->entityPool[ecs->entityPoolCount--];
        DBCEntity gen = DBC_ECS_GET_ENTITY_GEN(retval);
        return DBC_ECS_SET_ENTITY_GEN(retval, gen + 1);
    }
    else {
        DBCEntity retval = ecs->nextEntity;
        ecs->nextEntity++;
        return retval;
    }
}

void dbc_ecsEntityDestroy(DBCECS* ecs, DBCEntity entity) {
    PARAM_CHECK(ecs != DBC_ECS_INVALID_COMPONENT_TYPE && entity != DBC_ECS_INVALID_ENTITY,
        if (ecs) { ecs->code = ERR_ILLEGAL_PARAMS; }
        return;
    );

    for(size_t i = 0; i < ecs->arrayCount; i++) {
        dbc_ecsArrDestroyComponent(&ecs->arrays[i], entity);
    }

    if (ecs->entityPoolCount >= ecs->entityPoolCap) {
        size_t tgt = ecs->entityPoolCap == 0 ? 10 : ecs->entityPoolCap * 2;
        void* newm = dbc_allocOrResize(
            ecs->a,
            ecs->entityPool,
            ecs->entityPoolCap * sizeof(*ecs->entityPool),
            tgt * sizeof(*ecs->entityPool)
        );

        if (!newm) {
            ecs->code = ERR_ALLOC_FAIL;
            DBC_WARN("Failed to resize entity pool, dropping entity id: {uint64_t}", entity);
            return;
        }

        ecs->entityPool = newm;
        ecs->entityPoolCap = tgt;
    }

    ecs->entityPool[ecs->entityPoolCount++] = entity;
}

DBCECSArray* dbc_ecsComponentArrayGet(DBCECS* ecs, DBCComponentType componentType) {
    PARAM_CHECK(ecs && componentType != DBC_ECS_INVALID_COMPONENT_TYPE,
        if (ecs) { ecs->code = ERR_ILLEGAL_PARAMS; }
        return NULL;
    );

    return &ecs->arrays[componentType - 1];
}

void* dbc_ecsComponentCreate(DBCECS* ecs, DBCComponentType componentType, DBCEntity entity) {
    PARAM_CHECK(ecs && componentType != DBC_ECS_INVALID_COMPONENT_TYPE && entity != DBC_ECS_INVALID_ENTITY,
        if (ecs) { ecs->code = ERR_ILLEGAL_PARAMS; }
        return NULL;
    );

    DBCEntity id = DBC_ECS_GET_ENTITY_ID(entity);
    DBCECSArray* arr = &ecs->arrays[componentType - 1];

    if (id >= arr->sparseCap) {
        size_t tgt = arr->sparseCap == 0 ? 10 : arr->sparseCap * 2;
        while(id >= tgt) { tgt *= 2; }

        void* newm = dbc_allocOrResize(
            ecs->a,
            arr->sparse,
            arr->sparseCap * sizeof(*arr->sparse),
            tgt * sizeof(*arr->sparse)
        );

        if (!newm) {
            ecs->code = ERR_ALLOC_FAIL;
            return NULL;
        }

        dbc_zeroNewMemory(
            newm,
            arr->sparseCap * sizeof(*arr->sparse),
            tgt * sizeof(*arr->sparse)
        );

        arr->sparseCap = tgt;
        arr->sparse = newm;
    }

    if (arr->count >= arr->cap) {
        size_t tgt = arr->cap == 0 ? 10 : arr->cap * 2;
        void* newComponents = dbc_allocOrResize(
            ecs->a,
            arr->components,
            arr->cap * arr->typeSize,
            tgt * arr->typeSize
        );

        if (!newComponents) {
            ecs->code = ERR_ALLOC_FAIL;
            return NULL;
        }

        void* newEntities = dbc_allocOrResize(
            ecs->a,
            arr->entityIDs,
            arr->cap * sizeof(*arr->entityIDs),
            tgt * sizeof(*arr->entityIDs)
        );

        if (!newEntities) {
            // Little awkward on what to do with newComponents here, but I guess I'm just
            // gonna assign it and leave? The cap won't accurately reflect its size any more,
            // but hopefully any halfway intelligent allocator would notice that and not realloc
            // it in the future.

            arr->components = newComponents;
            ecs->code = ERR_ALLOC_FAIL;
            return NULL;
        }

        dbc_zeroNewMemory(
            newComponents,
            arr->cap * arr->typeSize,
            tgt * arr->typeSize
        );

        dbc_zeroNewMemory(
            newEntities,
            arr->cap * sizeof(*arr->entityIDs),
            tgt * sizeof(*arr->entityIDs)
        );

        arr->cap = tgt;
        arr->components = newComponents;
        arr->entityIDs = newEntities;
    }

    size_t index = arr->count++;

    DBCECSSparseMap* map = &arr->sparse[id];
    map->entity = entity;
    map->index = index;

    arr->entityIDs[index] = entity;

    uint8_t* components = arr->components;
    return components + (index * arr->typeSize);
}

void dbc_ecsComponentDestroy(DBCECS* ecs, DBCComponentType componentType, DBCEntity entity) {
    PARAM_CHECK(ecs && componentType != DBC_ECS_INVALID_COMPONENT_TYPE && entity != DBC_ECS_INVALID_ENTITY,
        if (ecs) { ecs->code = ERR_ILLEGAL_PARAMS; }
        return;
    );

    DBCECSArray* arr = &ecs->arrays[componentType - 1];
    dbc_ecsArrDestroyComponent(arr, entity);
}

void* dbc_ecsComponentGet(DBCECS* ecs, DBCComponentType componentType, DBCEntity entity) {
    PARAM_CHECK(ecs && componentType != DBC_ECS_INVALID_COMPONENT_TYPE && entity != DBC_ECS_INVALID_ENTITY,
        if (ecs) { ecs->code = ERR_ILLEGAL_PARAMS; }
        return NULL;
    );

    DBCECSArray* arr = &ecs->arrays[componentType - 1];
    DBCEntity id = DBC_ECS_GET_ENTITY_ID(entity);

    if (id >= arr->sparseCap) {
        ecs->code = ERR_NO_MATCH;
        return NULL;
    }

    const DBCECSSparseMap* map = &arr->sparse[id];

    DBCEntity curGen = DBC_ECS_GET_ENTITY_GEN(map->entity);
    DBCEntity expectGen = DBC_ECS_GET_ENTITY_GEN(entity);

    if (curGen != expectGen) {
        DBC_WARN("Expected generation {uint8_t}, got generation {uint8_t}", (uint8_t)expectGen, (uint8_t)curGen);
        ecs->code = ERR_USE_AFTER_FREE;
        return NULL;
    }

    uint8_t* components = arr->components;
    return components + (arr->typeSize * map->index);
}

ErrorCode dbc_ecsIterate(DBCECS* ecs, DBCComponentType componentType, DBCSystem system) {
    PARAM_CHECK(ecs && system && componentType != DBC_ECS_INVALID_COMPONENT_TYPE,
        if (ecs) { ecs->code = ERR_ILLEGAL_PARAMS; }
        return ERR_ILLEGAL_PARAMS;
    );

    DBCECSArray* arr = &ecs->arrays[componentType - 1];
    size_t typeSize = arr->typeSize;
    uint8_t* mem = arr->components;

    ErrorCode code = ERR_SUCCESS;
    for(size_t i = 0; i < arr->count; i++) {
        if ((code = system(ecs, componentType, arr->entityIDs[i], mem + (i * typeSize)))) {
            return code;
        }
    }

    return code;
}
