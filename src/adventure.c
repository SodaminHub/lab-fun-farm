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
    int entity_count,
    const char* last_event)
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

    if (last_event != NULL && last_event[0] != '\0') {
        printf("Последнее событие: %s\n", last_event);
    }
    else {
        printf("Последнее событие: нет\n");
    }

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

            printf("\nЛестница U разрушена! Необходима эвакуация!\n");
        }
    }

    if (player->stamina < 0)
    {
        player->stamina = 0;
    }

    if (player->stamina == 0)
    {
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
    int entity_count,
    char item_names[MAX_ITEMS][MAX_NAME_LEN],
    int* resources_collected,
    int* monsters_defeated,
    char* last_event)
{
    if (player == NULL || map == NULL ||
        player_y == NULL || player_x == NULL ||
        moves == NULL || emergency_evacuation == NULL ||
        (entity_count > 0 && entities == NULL) ||
        entity_count < 0 ||
        item_names == NULL ||
        resources_collected == NULL ||
        monsters_defeated == NULL ||
        last_event == NULL)
    {
        return TURN_EVACUATE;
    }
    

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
        if (*emergency_evacuation)
        {
            return TURN_EVACUATE;
        }

        if (map->cells[*player_y][*player_x] == 'D')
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

    int target_y = *player_y;
    int target_x = *player_x;

    switch (key)
    {
    case 'w':
    case 'W':
    case 0x0446:
    case 0x0426:
        target_y--;
        break;

    case 's':
    case 'S':
    case 0x044B:
    case 0x042B:
        target_y++;
        break;

    case 'a':
    case 'A':
    case 0x0444:
    case 0x0424:
        target_x--;
        break;

    case 'd':
    case 'D':
    case 0x0432:
    case 0x0412:
        target_x++;
        break;

    default:
        return TURN_CONTINUE;
    }
        Entity* target_entity = find_entity_at(
        entities,
        entity_count,
        target_x,
        target_y);
   
    if (target_entity != NULL)
    {
        printf("Вы встретили сущность: %c\n", target_entity->symbol);

        if (target_entity->type == ENT_TREE ||
            target_entity->type == ENT_ROCK)
        {
            if (player->stamina < 2)
            {
                printf("Выносливость закончилась! Эвакуация!\n");
                return TURN_EVACUATE;
            }

            player->stamina -= 2;
            gather_resource(player, target_entity, item_names);
            if (!target_entity->is_alive)
            {
                (*resources_collected)++;
            }
            if (player->stamina <= 0)
            {
                return TURN_EVACUATE;
            }

            if (!target_entity->is_alive)
            {
                snprintf(
                    last_event,
                    128,
                    "%s уничтожено! Ресурс добыт.",
                    target_entity->type == ENT_TREE ? "Дерево" : "Камень");
            }
            else
            {
                snprintf(
                    last_event,
                    128,
                    "%s: прочность %d/%d",
                    target_entity->type == ENT_TREE ? "Дерево" : "Камень",
                    target_entity->hp,
                    target_entity->max_hp);
            }
        }
        else if (target_entity->type == ENT_HEAL)
        {
            *player_y = target_y;
            *player_x = target_x;

            use_healing_entity(player, target_entity);

            snprintf(
                last_event,
                128,
                "Использована аптечка: HP %d/%d, stamina %d/%d",
                player->hp,
                player->max_hp,
                player->stamina,
                player->max_stamina);
        }
        else if (target_entity->type == ENT_MONSTER)
        {
            if (player->stamina < 2)
            {
                printf("Выносливость закончилась! Эвакуация!\n");
                return TURN_EVACUATE;
            }

            player->stamina -= 2;
            fight_monster(
                player,
                target_entity,
                last_event,
                item_names);
            if (!target_entity->is_alive)
            {
                (*monsters_defeated)++;
            }

            if (player->hp <= 0 || player->stamina <= 0)
            {
                return TURN_EVACUATE;
            }
        }

        show_adventure_status(
            player,
            map,
            *player_y,
            *player_x,
            day,
            hour,
            0,
            entities,
            entity_count,
            last_event);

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

    if (player->hp <= 0)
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
        entities, entity_count,
        last_event);

    return TURN_CONTINUE;
}

static int finish_floor(
    Player* player,
    int* current_day,
    int* current_hour,
    int* current_floor)
{
    if (player == NULL || current_day == NULL ||
        current_hour == NULL || current_floor == NULL)
    {
        return 0;
    }

    int next_hour = *current_hour + 1;
    int crossed_midnight = 0;

    if (next_hour >= 24)
    {
        next_hour = 0;
        crossed_midnight = 1;
    }

    if (next_hour >= 2 && next_hour < 8)
    {
        printf("\nНаступило время эвакуации!\n");
        printf("Необходима эвакуация!\n");
        return 0;
    }

    player->stamina -= 5;

    if (player->stamina <= 0)
    {
        player->stamina = 0;
        printf("\nВы выбились из сил!\n");
        printf("Необходима эвакуация!\n");
        return 0;
    }

    if (crossed_midnight)
    {
        (*current_day)++;
    }

    *current_hour = next_hour;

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

static void apply_emergency_penalty(
    Player* player,
    int* current_day,
    int* current_hour,
    char* last_event)
{
    if (player == NULL || current_day == NULL ||
        current_hour == NULL)
    {
        return;
    }

    player->gold /= 2;
    (*current_day)++;
    *current_hour = 8;

    printf("\nВы эвакуированы домой!\n");
    printf("Потеряна половина золота.\n");
    printf("Наступил новый день. Время: 08:00.\n");

    if (last_event != NULL)
    {
        snprintf(
            last_event,
            128,
            "Аварийная эвакуация! Потеряна половина золота.");
    }
}

static void write_adventure_diary(
    int day,
    int floor,
    int resources_collected,
    int monsters_defeated,
    const char* result)
{
    FILE* file = fopen("diary.txt", "a");

    if (file == NULL)
    {
        printf("Ошибка открытия дневника!\n");
        return;
    }

    fprintf(file, "\n=== ОТЧЁТ О ПРИКЛЮЧЕНИИ ===\n");
    fprintf(file, "День: %d\n", day);
    fprintf(file, "Последний этаж: %d\n", floor);
    fprintf(file, "Добыто ресурсов: %d\n", resources_collected);
    fprintf(file, "Побеждено монстров: %d\n", monsters_defeated);
    fprintf(file, "Результат: %s\n", result != NULL ? result : "Неизвестно");

    if (ferror(file))
    {
        printf("Ошибка записи в дневник!\n");
    }

    if (fclose(file) != 0)
    {
        printf("Ошибка закрытия файла дневника!\n");
    }
}

void adventure(
    Player* player,
    int* current_day,
    int* current_hour,
    char item_names[MAX_ITEMS][MAX_NAME_LEN])
{
    if (!validate_adventure(player, current_day, current_hour))
    {
        return;
    }

    printf("\n=== БАШНЯ ===\n");

    int player_y = 1;
    int player_x = 1;
    int current_floor = 1;
    char last_event[128] = "Приключение началось";
    int resources_collected = 0;
    int monsters_defeated = 0;
    int expedition_day = *current_day;

    Map* map = NULL;

    while (1)
    {
        map = create_floor(current_floor, &player_y, &player_x);

        if (map == NULL)
        {
            printf("\nНе удалось создать этаж!\n");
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
            printf("\nОшибка создания массива сущностей!\n");

            write_adventure_diary(
                expedition_day,
                current_floor,
                resources_collected,
                monsters_defeated,
                "Ошибка создания сущностей");

            evacuate_player(&map);
            return;
        }

        show_adventure_status(
            player, map, player_y, player_x,
            *current_day, *current_hour, 1,
            entities, entity_count,
            last_event);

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
                entity_count,
                item_names,
                &resources_collected,
                &monsters_defeated,
                last_event);

            if (result == TURN_CONTINUE)
            {
                continue;
            }

            if (result == TURN_EXIT)
            {
                write_adventure_diary(
                    expedition_day,
                    current_floor,
                    resources_collected,
                    monsters_defeated,
                    "Обычное возвращение");
                free_entities(&entities);
                evacuate_player(&map);
                printf("\nВы вернулись домой!\n");
                
                return;
            }

            if (result == TURN_EVACUATE)
            {
                write_adventure_diary(
                    expedition_day,
                    current_floor,
                    resources_collected,
                    monsters_defeated,
                    "Аварийная эвакуация");
                free_entities(&entities);
                evacuate_player(&map);

                apply_emergency_penalty(
                    player,
                    current_day,
                    current_hour,
                    last_event);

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
            write_adventure_diary(
                expedition_day,
                current_floor,
                resources_collected,
                monsters_defeated,
                "Аварийная эвакуация");

            free_entities(&entities);
            evacuate_player(&map);

            apply_emergency_penalty(
                player,
                current_day,
                current_hour,
                last_event);

            return;
        }

        free_entities(&entities);
        evacuate_player(&map);
    }
}