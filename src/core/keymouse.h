//
// Created by admin on 2026/5/15.
//

#ifndef BTFERRET_KEYMOUSE_H
#define BTFERRET_KEYMOUSE_H

#include "btlib.h"

#ifdef __cplusplus
extern "C" {
#endif

    int keymouse_init();

    int send_key(int key);

    int send_mouse(char x,char y,char but);

    int send_mouse_click(char x, char y, char but, int interval_ms);

#ifdef __cplusplus
}
#endif

#endif //BTFERRET_KEYMOUSE_H