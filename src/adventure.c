#include "adventure.h"
#include "map.h"
#include "utils.h"
#include "entity.h"

#include <stdio.h>
#include <stdlib.h>
#include <conio.h>

typedef enum
{
    TURN_CONTINUE,
    TURN_NEXT_FLOOR,
    TURN_EXIT,
    TURN_EVACUATE
} TurnResult;

static int validate_adventure(
    Player* player,
    int* current_day,
    int* current_hour)
{
    if (player == NULL)
    {
        printf("Сначала создайте фермера!\n");
        return 0;
    }

    if (current_day == NULL || current_hour == NULL)
    {
        printf("Ошибка игрового времени!\n");
        return 0;
    }

    if (player->stamina <= 0)
    {
        printf("Недостаточно выносливости для приключения!\n");
        return 0;
    }

    if (*current_hour >= 2 && *current_hour < 8)
    {
        printf("После 02:00 нельзя отправляться в приключение! Пора отдохнуть!\n");
        return 0;
    }

    return 1;
}

static Map* create_floor(
    int current_floor,
    int* player_y,
    int* player_x)
{
    int height = MIN_MAP_SIZE +
        rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);

    int width = MIN_MAP_SIZE +
        rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);

    Map* map = create_map(width, height);

    if (map == NULL)
    {
        printf("Ошибка создания карты!\n");
        return NULL;
    }

    map->floor = current_floor;

    int map_created = 0;
    int stair_y = -1;
    int stair_x = -1;

    for (int attempt = 0; attempt < 100; attempt++)
    {
        generate_map(map);

        *player_y = 1;
        *player_x = 1;

        map->cells[*player_y][*player_x] = 'D';

        if (!place_stairs_up(map, &stair_y, &stair_x))
        {
            continue;
        }

        if (possible_path(
            map,
            *player_y,
            *player_x,
            stair_y,
            stair_x))
        {
            map_created = 1;
            break;
        }
    }

    if (!map_created)
    {
        printf("Не удалось создать проходимый этаж!\n");
        free_map(&map);
        return NULL;
    }

    return map;
}

static void show_adventure_status(
    Player* player,
    Map* map,
    int player_y,
    int player_x,
    int day,
    int hour,
    int show_floor_info,
    Entity* entities,
    int entity_count)
{
    if (show_floor_info)
    {
        printf("\nЭтаж: %d\n", map->floor);
        printf("Размер карты: %d x %d\n",
            map->height, map->width);
    }

    printf("\nДень: %d | Время: %02d:00\n", day, hour);

    printf("Здоровье: %d/%d | Выносливость: %d/%d | Золото: %d\n",
        player->hp, player->max_hp,
        player->stamina, player->max_stamina,
        player->gold);

    printf("Вес: %d/%d | Нагрузка: %s\n",
        player->backpack.current_weight,
        player->backpack.max_capacity,
        player->backpack.load_state == LIGHT ? "Налегке" :
        player->backpack.load_state == NORMAL ? "Норма" : "Перегруз");

    print_map(
        map,
        player_y,
        player_x,
        entities,
        entity_count);
}

static int process_player_move(
    Player* player,
    Map* map,
    int player_y,
    int player_x,
    int* moves,
    int* emergency_evacuation)
{
    (*moves)++;

    int stamina_cost =
        player->backpack.load_state == OVERLOADED ? 3 : 1;

    player->stamina -= stamina_cost;

    if (*moves % 5 == 0)
    {
        int stair_collapsed =
            collapse_floor(map, player_y, player_x);

        if (stair_collapsed && !(*emergency_evacuation))
        {
            *emergency_evacuation = 1;
            player->gold /= 2;

            printf("\nЛестница U разрушена! Необходима эвакуация!\n");
            printf("Потеряна половина золота.\n");
        }
    }

    if (player->stamina < 0)
    {
        player->stamina = 0;
    }

    if (player->stamina == 0)
    {
        if (!(*emergency_evacuation))
        {
            player->gold /= 2;
            printf("Потеряна половина золота.\n");
        }

        printf("\nВы выбились из сил! Необходима эвакуация!\n");
        return 1;
    }

    return 0;
}

static TurnResult handle_player_turn(
    Player* player,
    Map* map,
    int* player_y,
    int* player_x,
    int* moves,
    int* emergency_evacuation,
    int day,
    int hour,
    Entity* entities,
    int entity_count)
{
    int key;

    if (*emergency_evacuation)
    {
        printf("\nЛестница U разрушена! Нажмите Q для эвакуации!\n");
    }
    else
    {
        printf("\nW A S D | Q - домой\n");
    }

    key = _getwch();

    if (key == 'q' || key == 'Q' ||
        key == 0x0439 || key == 0x0419)
    {
        if (map->cells[*player_y][*player_x] == 'D' ||
            *emergency_evacuation)
        {
            return TURN_EXIT;
        }

        printf("Чтобы вернуться домой, найдите D!\n");
        return TURN_CONTINUE;
    }

    if (*emergency_evacuation)
    {
        printf("Нажмите Q для эвакуации!\n");
        return TURN_CONTINUE;
    }

    if (!control_player(map, player_y, player_x, key))
    {
        printf("Нельзя пройти в этом направлении!\n");
        return TURN_CONTINUE;
    }

    if (process_player_move(
        player, map, *player_y, *player_x,
        moves, emergency_evacuation))
    {
        return TURN_EVACUATE;
    }

    if (!(*emergency_evacuation) &&
        map->cells[*player_y][*player_x] == 'U')
    {
        return TURN_NEXT_FLOOR;
    }

    show_adventure_status(
        player, map, *player_y, *player_x,
        day, hour, 0,
        entities, entity_count);

    return TURN_CONTINUE;
}

static int finish_floor(
    Player* player,
    int* current_day,
    int* current_hour,
    int* current_floor)
{
    player->stamina -= 5;

    (*current_hour)++;

    if (*current_hour >= 24)
    {
        (*current_day)++;
        *current_hour = 0;
    }

    int evacuation_needed = 0;

    if (*current_hour >= 2 && *current_hour < 8)
    {
        printf("\nНаступило время эвакуации!\n");
        evacuation_needed = 1;
    }

    if (player->stamina <= 0)
    {
        player->stamina = 0;
        printf("\nВы выбились из сил!\n");
        evacuation_needed = 1;
    }

    if (evacuation_needed)
    {
        player->gold /= 2;

        printf("Потеряна половина золота.\n");
        printf("Необходима эвакуация!\n");

        return 0;
    }

    player->gold += BASE_REWARD * (*current_floor);

    printf("\nНаграда за этаж: %d золота!\n",
        BASE_REWARD * (*current_floor));

    (*current_floor)++;

    return 1;
}

static void evacuate_player(Map** map)
{
    free_map(map);
}

void adventure(Player* player, int* current_day, int* current_hour)
{
    if (!validate_adventure(player, current_day, current_hour))
    {
        return;
    }

    printf("\n=== БАШНЯ ===\n");

    int player_y = 1;
    int player_x = 1;
    int current_floor = 1;

    Map* map = NULL;

    while (1)
    {
        map = create_floor(current_floor, &player_y, &player_x);

        if (map == NULL)
        {
            return;
        }

        int entity_count = 0;

        Entity* entities = create_entities(
            map,
            current_floor,
            player_x,
            player_y,
            &entity_count);

        if (entities == NULL)
        {
            evacuate_player(&map);
            return;
        }

        show_adventure_status(
            player, map, player_y, player_x,
            *current_day, *current_hour, 1,
            entities, entity_count);

        int moves = 0;
        int emergency_evacuation = 0;

        while (1)
        {
            TurnResult result = handle_player_turn(
                player,
                map,
                &player_y,
                &player_x,
                &moves,
                &emergency_evacuation,
                *current_day,
                *current_hour,
                entities,
                entity_count);

            if (result == TURN_CONTINUE)
            {
                continue;
            }

            if (result == TURN_EXIT)
            {
                free_entities(&entities);
                evacuate_player(&map);
                printf("\nВы вернулись домой!\n");
                return;
            }

            if (result == TURN_EVACUATE)
            {
                free_entities(&entities);
                evacuate_player(&map);
                return;
            }

            if (result == TURN_NEXT_FLOOR)
            {
                break;
            }
        }

        if (!finish_floor(
            player,
            current_day,
            current_hour,
            &current_floor))
        {
            free_entities(&entities);
            evacuate_player(&map);
            return;
        }

        free_entities(&entities);
        evacuate_player(&map);
    }
}