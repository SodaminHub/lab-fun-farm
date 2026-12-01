#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"
#include "map.h"

#define MIN_ENTITIES 5
#define MAX_ENTITIES 15

#define BASE_RESOURCE_HP 10
#define BASE_MONSTER_HP 20

#define BASE_MONSTER_ATTACK 5
#define BASE_MONSTER_DEFENSE 2

#define ENTITY_GROWTH_MULTIPLIER 1.2
#define ENTITY_AREA_DIVISOR 10

typedef enum EntityType
{
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER
} EntityType;


typedef struct Entity
{
    EntityType type;
    char symbol;

    int x;
    int y;

    int hp;
    int max_hp;

    int attack;
    int defense;

    int drop_item_id;

    int is_alive;
} Entity;

Entity* create_entities(
    const Map* map,
    int floor,
    int player_x,
    int player_y,
    int* entity_count);

void free_entities(Entity** entities);
#endif
