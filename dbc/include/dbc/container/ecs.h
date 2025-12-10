#ifndef DBC_ECS_H
#define DBC_ECS_H

#include "dbc/core/allocator.h"
#include "dbc/core/optionals.h"

#define DBC_ECS_MAX_TYPENAME 128

typedef uint64_t DBCEntity;
typedef uint64_t DBCComponentType;

#define DBC_ECS_ENTITY_ID_BITS 58
// Generation bit count is implicitly (sizeof(entity) * 8) - entityid_bits


#define DBC_ECS_ID_MASK ((1ull << DBC_ECS_ENTITY_ID_BITS) - 1)
#define DBC_ECS_GEN_MASK (~DBC_ECS_ID_MASK)
#define DBC_ECS_GET_ENTITY_ID(entity) (((entity) & DBC_ECS_ID_MASK) - 1)
#define DBC_ECS_GET_ENTITY_GEN(entity) (((entity) & DBC_ECS_GEN_MASK) >> DBC_ECS_ENTITY_ID_BITS)
#define DBC_ECS_SET_ENTITY_ID(entity, id) (((entity) & ~DBC_ECS_ID_MASK) | ((id) + 1))
#define DBC_ECS_SET_ENTITY_GEN(entity, gen) (((entity) & ~DBC_ECS_GEN_MASK) | ((gen) << DBC_ECS_ENTITY_ID_BITS))

#define DBC_ECS_INVALID_COMPONENT_TYPE 0
#define DBC_ECS_INVALID_ENTITY 0

typedef struct {
    DBCEntity entity;
    size_t index;
} DBCECSSparseMap;

typedef struct {
    void* components;
    DBCECSSparseMap* sparse;
    size_t sparseCap;
    DBCEntity* entityIDs;
    size_t count, cap, typeSize;
    char typeName[DBC_ECS_MAX_TYPENAME];
} DBCECSArray;

typedef struct {
    ErrorCode code;
    DBCAllocator* a;
    DBCECSArray* arrays;
    size_t arrayCount, arrayCap;
    DBCEntity* entityPool;
    size_t entityPoolCount, entityPoolCap;
    DBCEntity nextEntity;
} DBCECS;

typedef ErrorCode (*DBCSystem)(DBCECS* ecs, DBCComponentType type, DBCEntity entity, void* component);

ErrorCode dbc_ecsInit(DBCECS* ecs, DBCAllocator* nullable allocator);
void dbc_ecsDeinit(DBCECS* ecs);

DBCComponentType __dbc_ecsRegisterType(DBCECS* ecs, size_t typeSize, const char* typeName);
#define dbc_ecsRegisterType(ecs, type) __dbc_ecsRegisterType(ecs, sizeof(type), #type)

DBCComponentType dbc_ecsComponentTypeByName(DBCECS* ecs, const char* name);

DBCEntity dbc_ecsEntityCreate(DBCECS* ecs);
void dbc_ecsEntityDestroy(DBCECS* ecs, DBCEntity entity);
DBCECSArray* dbc_ecsComponentArrayGet(DBCECS* ecs, DBCComponentType componentType);
void* dbc_ecsComponentCreate(DBCECS* ecs, DBCComponentType componentType, DBCEntity entity);
void dbc_ecsComponentDestroy(DBCECS* ecs, DBCComponentType componentType, DBCEntity entity);
void* dbc_ecsComponentGet(DBCECS* ecs, DBCComponentType componentType, DBCEntity entity);
ErrorCode dbc_ecsIterate(DBCECS* ecs, DBCComponentType componentType, DBCSystem system);

#endif //DBC_ECS_H
