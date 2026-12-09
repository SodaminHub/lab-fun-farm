#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"
#include "map.h"

#define MIN_ENTITIES 10
#define MAX_ENTITIES 150

#define BASE_RESOURCE_HP 10
#define BASE_MONSTER_HP 20

#define BASE_MONSTER_ATTACK 5
#define BASE_MONSTER_DEFENSE 2

#define ENTITY_GROWTH_MULTIPLIER 1.2
#define ENTITY_AREA_DIVISOR 10

#define MONSTER_TROPHY_CHANCE 30

#define MIMIC_CHANCE 30

#define CHEST_GOLD_REWARD 50
#define CHEST_HP_RESTORE 25
#define CHEST_RARE_ITEMS_COUNT 3


typedef enum EntityType
{
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER,
    ENT_CHEST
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
    int gold_reward;

    int is_alive;
} Entity;

Entity* create_entities(
    const Map* map,
    int floor,
    int player_x,
    int player_y,
    int* entity_count);

void free_entities(Entity** entities);

Entity* find_entity_at(
    Entity* entities,
    int entity_count,
    int x,
    int y);


void gather_resource(
    Player* player,
    Entity* entity,
    char item_names[MAX_ITEMS][MAX_NAME_LEN]);

void use_healing_entity(Player* player, Entity* entity);

int fight_monster(
    Player* player,
    Entity* monster,
    char* last_event,
    char item_names[MAX_ITEMS][MAX_NAME_LEN],
    int godmode);

int open_treasure_chest(
    Player* player,
    Entity* chest,
    int current_floor,
    char* last_event,
    char item_names[MAX_ITEMS][MAX_NAME_LEN],
    int godmode);
#endif