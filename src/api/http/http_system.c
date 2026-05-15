#include "http_handlers.h"

/*!
 * \brief 系统信息 HTTP Handler
 */
void system_handler(struct mg_connection *c, struct mg_http_message *hm)
{
    /* ================= GET ================= */
    if (mg_strcmp(hm->method, mg_str("GET")) == 0)
    {
        if (mg_match(hm->uri, mg_str(API_SYSTEM "/time"), NULL))
        {
            time_t now = 0;
            system_get_time(&now);

            mg_http_reply(c, 200, cors_headers,
                          "{\"code\":0,\"msg\":\"ok\",\"data\":{\"timestamp\":%lu}}\n",
                          (unsigned long)now);
            return;
        }

        if (mg_match(hm->uri, mg_str(API_SYSTEM "/cpu"), NULL))
        {
            system_cpu_info_t cpu;
            system_get_cpu_info(&cpu);

            mg_http_reply(c, 200, cors_headers,
                          "{\"code\":0,\"msg\":\"ok\",\"data\":{\"freq_mhz\":%.2f,\"load\":%.2f}}\n",
                          cpu.freq_mhz, cpu.load);
            return;
        }

        if (mg_match(hm->uri, mg_str(API_SYSTEM "/temp"), NULL))
        {
            float temp = 0.0f;
            system_get_temp(&temp);

            mg_http_reply(c, 200, cors_headers,
                          "{\"code\":0,\"msg\":\"ok\",\"data\":{\"temperature\":%.2f}}\n",
                          temp);
            return;
        }

        mg_http_reply(c, 404, cors_headers,
                      "{\"code\":1,\"msg\":\"Not Found\"}\n");
        return;
    }

    /* ================= PUT ================= */
    if (mg_strcmp(hm->method, mg_str("PUT")) == 0 ||
        mg_strcmp(hm->method, mg_str("POST")) == 0 &&
        mg_match(hm->uri, mg_str(API_SYSTEM "/time"), NULL))
    {
        char *body = (char *)malloc(hm->body.len + 1);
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

        cJSON *ts_item = cJSON_GetObjectItem(root, "timestamp");
        if (!ts_item || !cJSON_IsNumber(ts_item))
        {
            cJSON_Delete(root);
            mg_http_reply(c, 400, cors_headers,
                          "{\"code\":1,\"msg\":\"Missing timestamp\"}\n");
            return;
        }

        time_t t = (time_t)ts_item->valuedouble;
        cJSON_Delete(root);

        if (system_set_time(t) == 0)
        {
            mg_http_reply(c, 200, cors_headers,
                          "{\"code\":0,\"msg\":\"time set ok\"}\n");
        }
        else
        {
            mg_http_reply(c, 500, cors_headers,
                          "{\"code\":1,\"msg\":\"Failed to set time\"}\n");
        }
        return;
    }

    /* ================= Method Not Allowed ================= */
    mg_http_reply(c, 405, cors_headers,
                  "{\"code\":1,\"msg\":\"Method Not Allowed\"}\n");
}