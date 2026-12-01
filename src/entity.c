#include "entity.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static EntityType get_random_entity_type(void);

static void initialize_entity(
    Entity* entity,
    EntityType type,
    int x,
    int y,
    int floor);

static int get_entity_count(const Map* map)
{
    if (map == NULL)
    {
        return 0;
    }

    int area = (map->width - 2) * (map->height - 2);

    int count = area / ENTITY_AREA_DIVISOR;

    if (count < MIN_ENTITIES)
    {
        count = MIN_ENTITIES;
    }

    if (count > MAX_ENTITIES)
    {
        count = MAX_ENTITIES;
    }

    return count;
}

Entity* create_entities(
    const Map* map,
    int floor,
    int* entity_count)
{
    if (map == NULL || entity_count == NULL)
    {
        return NULL;
    }

    *entity_count = get_entity_count(map);

    Entity* entities = malloc(
        *entity_count * sizeof(Entity));

    if (entities == NULL)
    {
        printf("Ошибка выделения памяти для сущностей!\n");
        *entity_count = 0;
        return NULL;
    }

    for (int i = 0; i < *entity_count; i++)
    {
        EntityType type = get_random_entity_type();

        initialize_entity(
            &entities[i],
            type,
            0,
            0,
            floor
        );
    }

    return entities;
}

static EntityType get_random_entity_type(void)
{
    return (EntityType)(rand() % 4);
}

static void initialize_entity(
    Entity* entity,
    EntityType type,
    int x,
    int y,
    int floor)
{
    entity->type = type;
    entity->x = x;
    entity->y = y;
    entity->is_alive = 1;

    entity->attack = 0;
    entity->defense = 0;
    entity->drop_item_id = ID_EMPTY;

    switch (type)
    {
    case ENT_TREE:
        entity->symbol = 'T';
        entity->hp = BASE_RESOURCE_HP * floor;
        entity->drop_item_id = ID_WOOD;
        break;

    case ENT_ROCK:
        entity->symbol = 'R';
        entity->hp = BASE_RESOURCE_HP * 2 * floor;
        entity->drop_item_id = ID_STONE;
        break;

    case ENT_HEAL:
        entity->symbol = '+';
        entity->hp = 1;
        break;

    case ENT_MONSTER:
        entity->symbol = 'M';
        entity->hp = BASE_MONSTER_HP * floor;
        entity->attack = BASE_MONSTER_ATTACK * floor;
        entity->defense = BASE_MONSTER_DEFENSE * floor;
        break;
    }

    entity->max_hp = entity->hp;
}

static int is_valid_entity_position(
    const Map* map,
    const Entity* entities,
    int entity_count,
    int x,
    int y);