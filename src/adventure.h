#ifndef ADVENTURE_H
#define ADVENTURE_H

#include "player.h"

void adventure(
    Player* player,
    int* current_day,
    int* current_hour,
    char item_names[MAX_ITEMS][MAX_NAME_LEN],
    int godmode);

#endif