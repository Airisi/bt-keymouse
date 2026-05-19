//
// Created by admin on 2026/5/15.
//

#ifndef BTFERRET_KEYMOUSE_H
#define BTFERRET_KEYMOUSE_H

#include "btlib.h"
#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

    int keymouse_init();

    void keymouse_lock(void);
    void keymouse_unlock(void);

    /* =========================================================
     * 按下 / 松开 / 单击
     * ========================================================= */
    int send_key_down(int key);
    int send_key_up(int key);
    int send_key(int key);

    /* =========================================================
     * 组合键（可选扩展）
     * ========================================================= */
    int send_key_combo(int modifier_key,
                       int normal_key,
                       int interval_ms);

    /* =========================================================
     * 全部释放（防卡键）
     * ========================================================= */
    int release_all_keys(void);

    int send_mouse(char x,char y,char but);

    int send_mouse_click(char x, char y, char but, int interval_ms);

#ifdef __cplusplus
}
#endif

#endif //BTFERRET_KEYMOUSE_H