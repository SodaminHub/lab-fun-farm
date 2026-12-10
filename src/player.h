
#ifndef PLAYER_H
#define PLAYER_H

#define MAX_NAME_LEN 64
#define INVENTORY_SIZE 10

#define MAX_ITEMS 10

#define BASE_BACKPACK_CAPACITY 35
#define POUCH_CAPACITY_BONUS 10
#define POUCH_PRICE 50


typedef enum ItemId {
    ID_EMPTY = 0,
    ID_WOOD,
    ID_STONE,
    ID_SEEDS,
    ID_HOE,
    ID_APPLE,
    ID_SHOVEL,
    ID_IRON,
    ID_ROPE,
    ID_CHAINSAW
} ItemId;

typedef enum LoadState {
    LIGHT,
    NORMAL,
    OVERLOADED
} LoadState;

typedef struct Backpack {
    int slots[INVENTORY_SIZE];
    int current_weight;
    int max_capacity;
    LoadState load_state;
} Backpack;

typedef struct Stats {
    int total_steps;

    int trees_collected;
    int rocks_collected;
    int healing_items_collected;

    int monsters_defeated;

    int max_floor;

    int max_damage_dealt;
    int max_damage_received;

    double fastest_floor_time;
    double total_play_time;
} Stats;

#define BASE_HEALTH 100
#define BASE_STAMINA 50
#define BASE_GOLD 100
#define BASE_ATTACK 5
#define BASE_DEFENSE 2

typedef struct Player {
    char name[MAX_NAME_LEN];

    int hp;
    int max_hp;

    int stamina;
    int max_stamina;

    int gold;

    int attack;
    int defense;

    int x;
    int y;

    Backpack backpack;

    Stats stats;
} Player;

Player* create_player(const char* initial_name);
void free_player(Player** player);
void show_player(const Player* player);

int get_item_weight(int item_id);
void update_backpack(Backpack* backpack);
void show_stats(const Player* player);

#endif

