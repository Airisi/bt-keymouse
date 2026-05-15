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

        send_mouse(
                (char)get_json_int(root, "dx", 0),
                (char)get_json_int(root, "dy", 0),
                0
        );

        cJSON_Delete(root);
        return reply_ok(c);
    }

    /* ================= mouse down ================= */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/mouse/down"), NULL))
    {
        root = parse_json_body(hm);
        if (!root) return reply_error(c, 400, "Invalid JSON"), (void)0;

        send_mouse(
                0, 0,
                (char)get_json_int(root, "button", MOUSE_BUTTON_LEFT)
        );

        cJSON_Delete(root);
        return reply_ok(c);
    }

    /* ================= mouse up ================= */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/mouse/up"), NULL))
    {
        send_mouse(0, 0, 0);
        return reply_ok(c);
    }

    /* ================= mouse scroll ================= */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/mouse/scroll"), NULL))
    {
        root = parse_json_body(hm);
        if (!root) return reply_error(c, 400, "Invalid JSON"), (void)0;

        send_mouse(0,
                   (char)get_json_int(root, "value", 0),
                   0
        );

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

        send_key_down(key->valueint);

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

        send_key_up(key->valueint);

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

    /* ================= 404 ================= */
    reply_error(c, 404, "Not Found");
}