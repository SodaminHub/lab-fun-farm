#ifndef SAVE_H
#define SAVE_H

#include "player.h"

int save_player(
    const Player* player,
    int current_day,
    int current_hour,
    const char* filename
);

int load_player(
    Player** player,
    int* current_day,
    int* current_hour,
    const char* filename
);

#endif
