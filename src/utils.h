#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include "player.h"


#define BASE_REWARD 20

int safe_scan(const char* format, void* value);
int find_item_id(const char catalog[MAX_ITEMS][MAX_NAME_LEN], const char* name);
int value_inventory(const int* inv, const char catalog[MAX_ITEMS][MAX_NAME_LEN]);
void load_item_catalog(char catalog[MAX_ITEMS][MAX_NAME_LEN], const char* filename);
int save_player_diary(
    const Player* player,
    int day,
    int hour,
    const char catalog[MAX_ITEMS][MAX_NAME_LEN]);
void write_adventure_diary(
    int day,
    int floor,
    int resources_collected,
    int monsters_defeated,
    int chests_opened,
    int treasures_found,
    int mimics_encountered,
    const char* result);
#endif
