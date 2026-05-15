#include "http_handlers.h"
#include <cJSON.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

/* ================= 工具函数 ================= */
static int is_post_or_put(struct mg_http_message *hm)
{
    return (mg_strcmp(hm->method, mg_str("POST")) == 0 ||
            mg_strcmp(hm->method, mg_str("PUT")) == 0);
}

/* ================= handler ================= */
void keymouse_handler(struct mg_connection *c, struct mg_http_message *hm)
{
    /* =========================================================
     * /keymouse/key
     * ========================================================= */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/key"), NULL))
    {
        char *body = malloc(hm->body.len + 1);
        if (!body)
        {
            mg_http_reply(c, 500, cors_headers,
                          "{\"code\":1,\"msg\":\"No memory\"}\n");
            return;
        }

        memcpy(body, hm->body.buf, hm->body.len);
        body[hm->body.len] = '\0';

        cJSON *root = cJSON_Parse(body);
        free(body);

        if (!root)
        {
            mg_http_reply(c, 400, cors_headers,
                          "{\"code\":1,\"msg\":\"Invalid JSON\"}\n");
            return;
        }

        cJSON *key = cJSON_GetObjectItem(root, "key");
        cJSON *mode = cJSON_GetObjectItem(root, "mode");

        if (!key || !cJSON_IsString(key))
        {
            cJSON_Delete(root);
            mg_http_reply(c, 400, cors_headers,
                          "{\"code\":1,\"msg\":\"Missing key\"}\n");
            return;
        }

        const char *k = key->valuestring;

        if (!mode || !cJSON_IsString(mode) ||
            strcmp(mode->valuestring, "single") == 0)
        {
            send_key(k[0]);
        }
        else if (strcmp(mode->valuestring, "string") == 0)
        {
            for (int i = 0; k[i] != '\0'; i++)
                send_key(k[i]);
        }

        cJSON_Delete(root);

        mg_http_reply(c, 200, cors_headers,
                      "{\"code\":0,\"msg\":\"ok\"}\n");
        return;
    }

    /* =========================================================
     * /keymouse/mouse
     * ========================================================= */
    if (is_post_or_put(hm) &&
        mg_match(hm->uri, mg_str(API_KEYMOUSE "/mouse"), NULL))
    {
        char *body = malloc(hm->body.len + 1);
        if (!body)
        {
            mg_http_reply(c, 500, cors_headers,
                          "{\"code\":1,\"msg\":\"No memory\"}\n");
            return;
        }

        memcpy(body, hm->body.buf, hm->body.len);
        body[hm->body.len] = '\0';

        cJSON *root = cJSON_Parse(body);
        free(body);

        if (!root)
        {
            mg_http_reply(c, 400, cors_headers,
                          "{\"code\":1,\"msg\":\"Invalid JSON\"}\n");
            return;
        }

        cJSON *action = cJSON_GetObjectItem(root, "action");

        if (!action || !cJSON_IsString(action))
        {
            cJSON_Delete(root);
            mg_http_reply(c, 400, cors_headers,
                          "{\"code\":1,\"msg\":\"Missing action\"}\n");
            return;
        }

        /* ================= move ================= */
        if (strcmp(action->valuestring, "move") == 0)
        {
            cJSON *x = cJSON_GetObjectItem(root, "x");
            cJSON *y = cJSON_GetObjectItem(root, "y");

            if (x && y && cJSON_IsNumber(x) && cJSON_IsNumber(y))
            {
                send_mouse((char)x->valueint,
                           (char)y->valueint,
                           0);
            }
        }

        /* ================= click ================= */
        else if (strcmp(action->valuestring, "click") == 0)
        {
            cJSON *x = cJSON_GetObjectItem(root, "x");
            cJSON *y = cJSON_GetObjectItem(root, "y");
            cJSON *button = cJSON_GetObjectItem(root, "button");
            cJSON *interval = cJSON_GetObjectItem(root, "interval_ms");

            char cx = 0;
            char cy = 0;
            int btn = 1;
            int delay = 50;

            if (x && cJSON_IsNumber(x)) cx = (char)x->valueint;
            if (y && cJSON_IsNumber(y)) cy = (char)y->valueint;

            if (interval && cJSON_IsNumber(interval))
                delay = interval->valueint;

            if (button && cJSON_IsString(button))
            {
                if (strcmp(button->valuestring, "right") == 0)
                    btn = 2;
                else if (strcmp(button->valuestring, "middle") == 0)
                    btn = 4;
                else
                    btn = 1;
            }

            send_mouse_click(cx, cy, btn, delay);
        }

        /* ================= scroll ================= */
        else if (strcmp(action->valuestring, "scroll") == 0)
        {
            cJSON *wheel = cJSON_GetObjectItem(root, "wheel");

            if (wheel && cJSON_IsNumber(wheel))
            {
                send_mouse(0, (char)wheel->valueint, 0);
            }
        }

        cJSON_Delete(root);

        mg_http_reply(c, 200, cors_headers,
                      "{\"code\":0,\"msg\":\"ok\"}\n");
        return;
    }

    /* ================= 404 ================= */
    mg_http_reply(c, 404, cors_headers,
                  "{\"code\":1,\"msg\":\"Not Found\"}\n");
}