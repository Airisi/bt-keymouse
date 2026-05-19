#include "http_handlers.h"
#include <cJSON.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

/* =========================================================
 * mouse button
 * ========================================================= */
#define MOUSE_BUTTON_NONE    0
#define MOUSE_BUTTON_LEFT    1
#define MOUSE_BUTTON_RIGHT   2
#define MOUSE_BUTTON_MIDDLE  4

/* =========================================================
 * utils
 * ========================================================= */
static int is_post_or_put(struct mg_http_message *hm)
{
    return (mg_strcmp(hm->method, mg_str("POST")) == 0 ||
            mg_strcmp(hm->method, mg_str("PUT")) == 0);
}

static void reply_ok(struct mg_connection *c)
{
    mg_http_reply(c, 200, cors_headers,
                  "{\"code\":0,\"msg\":\"ok\"}\n");
}

static void reply_error(struct mg_connection *c, int code, const char *msg)
{
    char buf[256];
    snprintf(buf, sizeof(buf),
             "{\"code\":1,\"msg\":\"%s\"}\n", msg);

    mg_http_reply(c, code, cors_headers, "%s", buf);
}

static cJSON *parse_json_body(struct mg_http_message *hm)
{
    char *body = malloc(hm->body.len + 1);
    if (!body) return NULL;

    memcpy(body, hm->body.buf, hm->body.len);
    body[hm->body.len] = '\0';

    cJSON *root = cJSON_Parse(body);
    free(body);

    return root;
}

static int get_json_int(cJSON *r, const char *k, int def)
{
    cJSON *o = cJSON_GetObjectItem(r, k);
    if (o && cJSON_IsNumber(o))
        return o->valueint;
    return def;
}

/* =========================================================
 * handler
 * ========================================================= */
void keymouse_handler(struct mg_connection *c,
                      struct mg_http_message *hm)
{
    cJSON *root = NULL;

    /* ================= mouse move ================= */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/mouse/move"), NULL))
    {
        root = parse_json_body(hm);
        if (!root) return reply_error(c, 400, "Invalid JSON"), (void)0;

        keymouse_lock();
        send_mouse(
                (char)get_json_int(root, "dx", 0),
                (char)get_json_int(root, "dy", 0),
                0
        );
        keymouse_unlock();

        cJSON_Delete(root);
        return reply_ok(c);
    }

    /* ================= mouse down ================= */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/mouse/down"), NULL))
    {
        root = parse_json_body(hm);
        if (!root) return reply_error(c, 400, "Invalid JSON"), (void)0;

        keymouse_lock();
        send_mouse(
                0, 0,
                (char)get_json_int(root, "button", MOUSE_BUTTON_LEFT)
        );
        keymouse_unlock();

        cJSON_Delete(root);
        return reply_ok(c);
    }

    /* ================= mouse up ================= */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/mouse/up"), NULL))
    {
        keymouse_lock();
        send_mouse(0, 0, 0);
        keymouse_unlock();
        return reply_ok(c);
    }

    /* ================= mouse scroll ================= */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/mouse/scroll"), NULL))
    {
        root = parse_json_body(hm);
        if (!root) return reply_error(c, 400, "Invalid JSON"), (void)0;

        keymouse_lock();
        send_mouse(0,
                   (char)get_json_int(root, "value", 0),
                   0
        );
        keymouse_unlock();

        cJSON_Delete(root);
        return reply_ok(c);
    }

    /* =====================================================
     * keyboard down
     * ===================================================== */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/keyboard/down"), NULL))
    {
        root = parse_json_body(hm);
        if (!root) return reply_error(c, 400, "Invalid JSON"), (void)0;

        cJSON *key = cJSON_GetObjectItem(root, "key");

        if (!key || !cJSON_IsNumber(key))
        {
            cJSON_Delete(root);
            return reply_error(c, 400, "Missing key");
        }

        keymouse_lock();
        send_key_down(key->valueint);
        keymouse_unlock();

        cJSON_Delete(root);
        return reply_ok(c);
    }

    /* =====================================================
     * keyboard up
     * ===================================================== */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/keyboard/up"), NULL))
    {
        root = parse_json_body(hm);
        if (!root) return reply_error(c, 400, "Invalid JSON"), (void)0;

        cJSON *key = cJSON_GetObjectItem(root, "key");

        if (!key || !cJSON_IsNumber(key))
        {
            cJSON_Delete(root);
            return reply_error(c, 400, "Missing key");
        }

        keymouse_lock();
        send_key_up(key->valueint);
        keymouse_unlock();

        cJSON_Delete(root);
        return reply_ok(c);
    }

    /* =====================================================
     * release all keys
     * ===================================================== */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/keyboard/release_all"), NULL))
    {
        release_all_keys();
        return reply_ok(c);
    }

    /* =====================================================
     * keyboard combo
     * ===================================================== */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/keyboard/combo"), NULL))
    {
        root = parse_json_body(hm);
        if (!root) return reply_error(c, 400, "Invalid JSON"), (void)0;

        cJSON *mods = cJSON_GetObjectItem(root, "modifiers");
        cJSON *key  = cJSON_GetObjectItem(root, "key");
        cJSON *interval = cJSON_GetObjectItem(root, "interval_ms");

        if (!key || !cJSON_IsNumber(key))
        {
            cJSON_Delete(root);
            return reply_error(c, 400, "Missing key");
        }

        int interval_ms = 50;
        if (interval && cJSON_IsNumber(interval))
            interval_ms = interval->valueint;

        /* modifiers down */
        if (mods && cJSON_IsArray(mods))
        {
            int n = cJSON_GetArraySize(mods);
            for (int i = 0; i < n; i++)
            {
                cJSON *m = cJSON_GetArrayItem(mods, i);
                if (m && cJSON_IsNumber(m))
                    send_key_down(m->valueint);
            }
        }

        /* key down */
        send_key_down(key->valueint);

        if (interval_ms > 0)
            usleep(interval_ms * 1000);

        /* key up */
        send_key_up(key->valueint);

        /* modifiers up */
        if (mods && cJSON_IsArray(mods))
        {
            int n = cJSON_GetArraySize(mods);
            for (int i = 0; i < n; i++)
            {
                cJSON *m = cJSON_GetArrayItem(mods, i);
                if (m && cJSON_IsNumber(m))
                    send_key_up(m->valueint);
            }
        }

        cJSON_Delete(root);
        return reply_ok(c);
    }

    /* =====================================================
     * unified command: mouse + keyboard in one request
     * ===================================================== */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/cmd"), NULL))
    {
        root = parse_json_body(hm);
        if (!root) return reply_error(c, 400, "Invalid JSON"), (void)0;

        /* ---- mouse ---- */
        cJSON *mouse = cJSON_GetObjectItem(root, "mouse");
        if (mouse && cJSON_IsObject(mouse))
        {
            int dx = get_json_int(mouse, "dx", 0);
            int dy = get_json_int(mouse, "dy", 0);
            int button = get_json_int(mouse, "button", 0);
            int click_delay = get_json_int(mouse, "click_delay_ms", 0);
            int scroll = get_json_int(mouse, "scroll", 0);

            keymouse_lock();

            if (dx != 0 || dy != 0 || button != 0)
                send_mouse((char)dx, (char)dy, (char)button);

            if (click_delay > 0 && button != 0)
            {
                usleep(click_delay * 1000);
                send_mouse(0, 0, 0);
            }

            if (scroll != 0)
                send_mouse(0, (char)scroll, 0);

            keymouse_unlock();
        }

        /* ---- keyboard ---- */
        cJSON *kbd = cJSON_GetObjectItem(root, "keyboard");
        if (kbd && cJSON_IsObject(kbd))
        {
            cJSON *mods_arr = cJSON_GetObjectItem(kbd, "modifiers");
            cJSON *keys_arr = cJSON_GetObjectItem(kbd, "keys");
            cJSON *hold_obj = cJSON_GetObjectItem(kbd, "hold");
            cJSON *interval_obj = cJSON_GetObjectItem(kbd, "interval_ms");

            int hold = (hold_obj && cJSON_IsTrue(hold_obj));
            int interval_ms = 50;
            if (interval_obj && cJSON_IsNumber(interval_obj))
                interval_ms = interval_obj->valueint;

            keymouse_lock();

            /* press modifiers */
            int n_mods = 0;
            if (mods_arr && cJSON_IsArray(mods_arr))
            {
                n_mods = cJSON_GetArraySize(mods_arr);
                for (int i = 0; i < n_mods; i++)
                {
                    cJSON *m = cJSON_GetArrayItem(mods_arr, i);
                    if (m && cJSON_IsNumber(m))
                        send_key_down(m->valueint);
                }
            }

            /* press keys */
            int n_keys = 0;
            if (keys_arr && cJSON_IsArray(keys_arr))
            {
                n_keys = cJSON_GetArraySize(keys_arr);
                for (int i = 0; i < n_keys; i++)
                {
                    cJSON *k = cJSON_GetArrayItem(keys_arr, i);
                    if (k && cJSON_IsNumber(k))
                        send_key_down(k->valueint);
                }
            }

            /* release if not hold */
            if (!hold)
            {
                if (interval_ms > 0)
                    usleep(interval_ms * 1000);

                /* release keys in reverse */
                if (keys_arr && cJSON_IsArray(keys_arr))
                {
                    for (int i = n_keys - 1; i >= 0; i--)
                    {
                        cJSON *k = cJSON_GetArrayItem(keys_arr, i);
                        if (k && cJSON_IsNumber(k))
                            send_key_up(k->valueint);
                    }
                }

                /* release modifiers in reverse */
                if (mods_arr && cJSON_IsArray(mods_arr))
                {
                    for (int i = n_mods - 1; i >= 0; i--)
                    {
                        cJSON *m = cJSON_GetArrayItem(mods_arr, i);
                        if (m && cJSON_IsNumber(m))
                            send_key_up(m->valueint);
                    }
                }
            }

            keymouse_unlock();
        }

        cJSON_Delete(root);
        return reply_ok(c);
    }

    /* ================= 404 ================= */
    reply_error(c, 404, "Not Found");
}