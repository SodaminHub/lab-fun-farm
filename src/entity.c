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

static int is_valid_entity_position(
    const Map* map,
    const Entity* entities,
    int entity_count,
    int x,
    int y,
    int player_x,
    int player_y);

Entity* create_entities(
    const Map* map,
    int floor,
    int player_x,
    int player_y,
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
        int x;
        int y;
        int attempts = 0;

        do
        {
            x = 1 + rand() % (map->width - 2);
            y = 1 + rand() % (map->height - 2);
            attempts++;

        } while (!is_valid_entity_position(
            map,
            entities,
            i,
            x,
            y,
            player_x,
            player_y) && attempts < 100);

        if (!is_valid_entity_position(
            map,
            entities,
            i,
            x,
            y,
            player_x,
            player_y))
        {
            *entity_count = i;
            break;
        }

        EntityType type = get_random_entity_type();

        initialize_entity(
            &entities[i],
            type,
            x,
            y,
            floor
        );
    }
    

    return entities;
}

static EntityType get_random_entity_type(void)
{
    return (EntityType)(rand() % 4);
}

static int get_scaled_value(int base_value, int floor)
{
    int value = base_value;

    for (int i = 1; i < floor; i++)
    {
        value = (int)(value * ENTITY_GROWTH_MULTIPLIER);
    }

    return value;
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
        entity->hp = get_scaled_value(BASE_RESOURCE_HP, floor);
        entity->drop_item_id = ID_WOOD;
        break;

    case ENT_ROCK:
        entity->symbol = 'R';
        entity->hp = get_scaled_value(BASE_RESOURCE_HP * 2, floor);
        entity->drop_item_id = ID_STONE;
        break;

    case ENT_HEAL:
        entity->symbol = '+';
        entity->hp = 1;
        break;

    case ENT_MONSTER:
        entity->symbol = 'M';
        entity->hp = get_scaled_value(BASE_MONSTER_HP, floor);
        entity->attack = get_scaled_value(BASE_MONSTER_ATTACK, floor);
        entity->defense = get_scaled_value(BASE_MONSTER_DEFENSE, floor);
        break;
    }

    entity->max_hp = entity->hp;
}

static int is_valid_entity_position(
    const Map* map,
    const Entity* entities,
    int entity_count,
    int x,
    int y,
    int player_x,
    int player_y)
{
    if (map == NULL || map->cells == NULL)
    {
        return 0;
    }

    if (x <= 0 || x >= map->width - 1 ||
        y <= 0 || y >= map->height - 1)
    {
        return 0;
    }

    if (map->cells[y][x] != '.')
    {
        return 0;
    }

    if (x == player_x && y == player_y)
    {
        return 0;
    }

    for (int i = 0; i < entity_count; i++)
    {
        if (entities[i].is_alive &&
            entities[i].x == x &&
            entities[i].y == y)
        {
            return 0;
        }
    }

    return 1;
}

void free_entities(Entity** entities)
{
    if (entities == NULL || *entities == NULL)
    {
        return;
    }

    printf(
        "Память массива сущностей по адресу %p освобождена\n",
        (void*)*entities);

    free(*entities);
    *entities = NULL;
}