#include "entity.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static EntityType get_random_entity_type(void);

static int get_scaled_value(int base_value, int floor);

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

    int obstacle_percent = MIN_OBSTACLE_PERCENT +
        rand() % (MAX_OBSTACLE_PERCENT - MIN_OBSTACLE_PERCENT + 1);

    int count = area * obstacle_percent / 100;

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
    entity->gold_reward = 0;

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
        entity->gold_reward = 20 * floor;
        break;

    case ENT_CHEST:
        entity->symbol = 'C';
        entity->hp = 1;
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
    return (EntityType)(rand() % 5);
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

static int calculate_damage(int attack, int defense)
{
    int damage = attack - (defense / 2);

    if (damage < 1)
    {
        damage = 1;
    }

    return damage;
}

static int add_trophy_to_backpack(Player* player)
{
    if (player == NULL)
    {
        return 0;
    }

    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        if (player->backpack.slots[i] == ID_EMPTY)
        {
            int random_item = 1 + rand() % (MAX_ITEMS - 1);

            player->backpack.slots[i] = random_item;

            update_backpack(&player->backpack);
            return random_item;
        }
    }

    return 0;
}

static void apply_damage(
    int* defender_hp,
    int attack,
    int defense)
{
    if (defender_hp == NULL)
    {
        return;
    }

    int damage = calculate_damage(attack, defense);

    *defender_hp -= damage;

    if (*defender_hp < 0)
    {
        *defender_hp = 0;
    }
}

static const int rare_items[CHEST_RARE_ITEMS_COUNT] = {
    ID_CHAINSAW,
    ID_IRON,
    ID_SHOVEL
};

int fight_monster(
    Player* player,
    Entity* monster,
    char* last_event,
    char item_names[MAX_ITEMS][MAX_NAME_LEN],
    int godmode)
{
    if (player == NULL || monster == NULL ||
        last_event == NULL || item_names == NULL ||
        !monster->is_alive)
    {
        return 0;
    }

    int monster_hp_before = monster->hp;

    /* Игрок атакует монстра */
    apply_damage(
        &monster->hp,
        player->attack,
        monster->defense);

    int damage_dealt = monster_hp_before - monster->hp;

    if (damage_dealt > player->stats.max_damage_dealt)
    {
        player->stats.max_damage_dealt = damage_dealt;
    }

    if (monster->hp <= 0)
    {
        monster->is_alive = 0;
        player->gold += monster->gold_reward;

        if (rand() % 100 < MONSTER_TROPHY_CHANCE)
        {
            int trophy_id = add_trophy_to_backpack(player);

            if (trophy_id > ID_EMPTY && trophy_id < MAX_ITEMS)
            {
                snprintf(
                    last_event,
                    128,
                    "Монстр побеждён! +%d золота, получено: %s!",
                    monster->gold_reward,
                    item_names[trophy_id]);
            }
            else
            {
                snprintf(
                    last_event,
                    128,
                    "Монстр побеждён! +%d золота. Рюкзак полон!",
                    monster->gold_reward);
            }
        }
        else
        {
            snprintf(
                last_event,
                128,
                "Монстр побеждён! +%d золота. Трофей не выпал.",
                monster->gold_reward);
        }

        return 1;
    }

    int player_hp_before = player->hp;

    /* Монстр атакует игрока */
    if (!godmode)
    {
        apply_damage(
            &player->hp,
            monster->attack,
            player->defense);
    }

    int damage_received = player_hp_before - player->hp;

    if (damage_received > player->stats.max_damage_received)
    {
        player->stats.max_damage_received = damage_received;
    }

    snprintf(
        last_event,
        128,
        "Монстр атаковал! Ваше HP: %d/%d",
        player->hp,
        player->max_hp);

    return 1;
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

Entity* find_entity_at(
    Entity* entities,
    int entity_count,
    int x,
    int y)
{
    if (entities == NULL || entity_count <= 0)
    {
        return NULL;
    }

    for (int i = 0; i < entity_count; i++)
    {
        if (entities[i].is_alive &&
            entities[i].x == x &&
            entities[i].y == y)
        {
            return &entities[i];
        }
    }

    return NULL;
}

void gather_resource(
    Player* player,
    Entity* entity,
    char item_names[MAX_ITEMS][MAX_NAME_LEN])
{
    if (player == NULL || entity == NULL ||
        item_names == NULL || !entity->is_alive)
    {
        return;
    }

    if (entity->type != ENT_TREE && entity->type != ENT_ROCK)
    {
        return;
    }

    entity->hp -= player->attack;

    if (entity->hp < 0)
    {
        entity->hp = 0;
    }

    printf(
        "\nВы добываете ресурс! Прочность: %d/%d\n",
        entity->hp,
        entity->max_hp);

    if (entity->hp == 0)
    {
        entity->is_alive = 0;

        int drop_id = entity->drop_item_id;
        int free_slot = -1;

        for (int i = 0; i < INVENTORY_SIZE; i++)
        {
            if (player->backpack.slots[i] == ID_EMPTY)
            {
                free_slot = i;
                break;
            }
        }

        if (drop_id <= ID_EMPTY || drop_id >= MAX_ITEMS)
        {
            printf("Ошибка: неизвестный предмет!\n");
            return;
        }

        if (free_slot == -1)
        {
            printf("Рюкзак полон! Предмет потерян.\n");
            return;
        }

        player->backpack.slots[free_slot] = drop_id;

        update_backpack(&player->backpack);

        printf(
            "Получен предмет: %s!\n",
            item_names[drop_id]);
    }
}

void use_healing_entity(Player* player, Entity* entity)
{
    if (player == NULL || entity == NULL ||
        !entity->is_alive || entity->type != ENT_HEAL)
    {
        return;
    }

    int old_hp = player->hp;
    int old_stamina = player->stamina;

    player->hp += 30;
    player->stamina += 15;

    if (player->hp > player->max_hp)
    {
        player->hp = player->max_hp;
    }

    if (player->stamina > player->max_stamina)
    {
        player->stamina = player->max_stamina;
    }

    entity->is_alive = 0;

    printf(
        "\nАптечка использована! HP: +%d, stamina: +%d\n",
        player->hp - old_hp,
        player->stamina - old_stamina);
}


int open_treasure_chest(
    Player* player,
    Entity* chest,
    int current_floor,
    char* last_event,
    char item_names[MAX_ITEMS][MAX_NAME_LEN],
    int godmode)
{
    if (player == NULL || chest == NULL ||
        last_event == NULL || item_names == NULL ||
        !chest->is_alive || chest->type != ENT_CHEST ||
        current_floor < 1)
    {
        return 0;
    }

    /* Проверяем, не оказался ли сундук Мимиком */
    if (rand() % 100 < MIMIC_CHANCE)
    {
        int mimic_floor = current_floor + 3;

        initialize_entity(
            chest,
            ENT_MONSTER,
            chest->x,
            chest->y,
            mimic_floor);

        snprintf(
            last_event,
            128,
            "Сундук оказался Мимиком! Начинается бой!");

        fight_monster(
            player,
            chest,
            last_event,
            item_names,
            godmode);

        return 1;
    }

    /* Игрок нашёл сокровище */
    player->gold += CHEST_GOLD_REWARD;

    int old_hp = player->hp;
    player->hp += CHEST_HP_RESTORE;

    if (player->hp > player->max_hp)
    {
        player->hp = player->max_hp;
    }

    /* Ищем свободный слот в рюкзаке */
    int free_slot = -1;

    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        if (player->backpack.slots[i] == ID_EMPTY)
        {
            free_slot = i;
            break;
        }
    }

    if (free_slot != -1)
    {
        int random_index = rand() % CHEST_RARE_ITEMS_COUNT;
        int item_id = rare_items[random_index];

        player->backpack.slots[free_slot] = item_id;
        update_backpack(&player->backpack);

        snprintf(
            last_event,
            128,
            "Сокровище найдено! +%d золота, %s, HP +%d!",
            CHEST_GOLD_REWARD,
            item_names[item_id],
            player->hp - old_hp);
    }
    else
    {
        snprintf(
            last_event,
            128,
            "Сокровище найдено! +%d золота, HP +%d. Рюкзак полон!",
            CHEST_GOLD_REWARD,
            player->hp - old_hp);
    }

    chest->is_alive = 0;

    return 1;
}
