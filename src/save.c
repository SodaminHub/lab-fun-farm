#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

int save_player(
    const Player* player,
    int current_day,
    int current_hour,
    const char* filename)
{
    if (player == NULL || filename == NULL)
    {
        printf("Ошибка: нет данных для сохранения!\n");
        return 0;
    }

    FILE* file = fopen(filename, "w");

    if (file == NULL)
    {
        printf("Не удалось открыть файл сохранения!\n");
        return 0;
    }

    const Stats* stats = &player->stats;

    fprintf(file, "FARM_SAVE_V1\n");
    fprintf(file, "%s\n", player->name);

    fprintf(file, "%d %d %d %d %d\n",
        player->hp, player->max_hp,
        player->stamina, player->max_stamina,
        player->gold);

    fprintf(file, "%d %d %d %d %d\n",
        player->attack, player->defense,
        player->x, player->y,
        player->backpack.max_capacity);

    fprintf(file, "%d %d %d\n",
        player->backpack.current_weight,
        player->backpack.load_state,
        current_day);

    fprintf(file, "%d\n", current_hour);

    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        fprintf(file, "%d ", player->backpack.slots[i]);
    }
    fprintf(file, "\n");

    fprintf(file, "%d %d %d %d %d %d %d %d %.2f %.2f\n",
        stats->total_steps,
        stats->trees_collected,
        stats->rocks_collected,
        stats->healing_items_collected,
        stats->monsters_defeated,
        stats->max_floor,
        stats->max_damage_dealt,
        stats->max_damage_received,
        stats->fastest_floor_time,
        stats->total_play_time);

    if (fclose(file) != 0)
    {
        printf("Ошибка при закрытии файла сохранения!\n");
        return 0;
    }

    printf("Игра успешно сохранена!\n");
    return 1;
}

int load_player(
    Player** player,
    int* current_day,
    int* current_hour,
    const char* filename)
{
    if (player == NULL || current_day == NULL ||
        current_hour == NULL || filename == NULL)
    {
        printf("Ошибка: неверные параметры загрузки!\n");
        return 0;
    }

    FILE* file = fopen(filename, "r");

    if (file == NULL)
    {
        printf("Файл сохранения не найден!\n");
        return 0;
    }

    Player* loaded = calloc(1, sizeof(Player));

    if (loaded == NULL)
    {
        printf("Ошибка выделения памяти!\n");
        fclose(file);
        return 0;
    }

    char header[32];
    int day = 0;
    int hour = 0;
    int load_state = -1;

    int valid =
        fscanf_s(file, "%31s", header, (unsigned)_countof(header)) == 1 &&
        strcmp(header, "FARM_SAVE_V1") == 0 &&
        fscanf_s(file, "%63s", loaded->name, (unsigned)_countof(loaded->name)) == 1 &&

        fscanf_s(file, "%d %d %d %d %d",
            &loaded->hp, &loaded->max_hp,
            &loaded->stamina, &loaded->max_stamina,
            &loaded->gold) == 5 &&

        fscanf_s(file, "%d %d %d %d %d",
            &loaded->attack, &loaded->defense,
            &loaded->x, &loaded->y,
            &loaded->backpack.max_capacity) == 5 &&

        fscanf_s(file, "%d %d %d",
            &loaded->backpack.current_weight,
            &load_state, &day) == 3 &&

        fscanf_s(file, "%d", &hour) == 1;

    for (int i = 0; valid && i < INVENTORY_SIZE; i++)
    {
        valid = fscanf_s(file, "%d",
            &loaded->backpack.slots[i]) == 1;
    }

    int* stat_values[] = {
        &loaded->stats.total_steps,
        &loaded->stats.trees_collected,
        &loaded->stats.rocks_collected,
        &loaded->stats.healing_items_collected,
        &loaded->stats.monsters_defeated,
        &loaded->stats.max_floor,
        &loaded->stats.max_damage_dealt,
        &loaded->stats.max_damage_received
    };

    for (int i = 0; valid && i < 8; i++)
    {
        valid = fscanf_s(file, "%d", stat_values[i]) == 1;
    }

    if (valid)
    {
        valid = fscanf_s(file, "%lf %lf",
            &loaded->stats.fastest_floor_time,
            &loaded->stats.total_play_time) == 2;
        loaded->backpack.load_state = (LoadState)load_state;

        if (!isfinite(loaded->stats.fastest_floor_time) ||
            !isfinite(loaded->stats.total_play_time) ||
            loaded->stats.trees_collected < 0 ||
            loaded->stats.rocks_collected < 0 ||
            loaded->stats.healing_items_collected < 0 ||
            loaded->stats.monsters_defeated < 0 ||
            loaded->stats.max_floor < 0 ||
            loaded->stats.max_damage_dealt < 0 ||
            loaded->stats.max_damage_received < 0 ||
            loaded->stats.fastest_floor_time < 0)
        {
            valid = 0;
        }
    }

    if (fclose(file) != 0)
    {
        valid = 0;
    }


    if (valid)
    {
        if (loaded->hp < 0 || loaded->hp > loaded->max_hp ||
            loaded->max_hp <= 0 ||
            loaded->stamina < 0 ||
            loaded->stamina > loaded->max_stamina ||
            loaded->max_stamina < 0 ||
            loaded->gold < 0 ||
            loaded->backpack.max_capacity <= 0 ||
            loaded->backpack.current_weight < 0 ||
            load_state < LIGHT || load_state > OVERLOADED ||
            day < 1 || hour < 0 || hour > 23 ||
            loaded->stats.total_steps < 0 ||
            loaded->stats.total_play_time < 0)
        {
            valid = 0;
        }

        for (int i = 0; valid && i < INVENTORY_SIZE; i++)
        {
            if (loaded->backpack.slots[i] < 0 ||
                loaded->backpack.slots[i] > ID_CHAINSAW)
            {
                valid = 0;
            }
        }
    }

    if (!valid)
    {
        printf("Файл сохранения повреждён или имеет неверный формат!\n");
        free(loaded);
        return 0;
    }

    update_backpack(&loaded->backpack);

    Player* old_player = *player;
    *player = loaded;
    *current_day = day;
    *current_hour = hour;

    if (old_player != NULL)
    {
        free_player(&old_player);
    }

    printf("Персонаж успешно загружен!\n");
    return 1;
}