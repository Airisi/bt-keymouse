#include "http_handlers.h"
#include <string.h>

typedef void (*http_handler_fn)(struct mg_connection *c, struct mg_http_message *hm);

typedef struct {
    const char *uri_prefix;
    http_handler_fn handler;
} http_route_t;

static http_route_t routes[] = {
    { API_SYSTEM,       system_handler  },
    { API_KEYMOUSE,     keymouse_handler },
    { NULL, NULL }
};

const char *cors_headers =
    "Content-Type: application/json\r\n"
    "Access-Control-Allow-Origin: *\r\n"
    "Access-Control-Allow-Methods: GET, PUT, POST, OPTIONS\r\n"
    "Access-Control-Allow-Headers: Content-Type\r\n";

void http_router(struct mg_connection *c, int ev, void *ev_data)
{
    if (ev != MG_EV_HTTP_MSG) return;

    struct mg_http_message *hm = (struct mg_http_message *) ev_data;

    if (mg_strcmp(hm->method, mg_str("OPTIONS")) == 0) {
        mg_http_reply(c, 200, cors_headers, "");
        return;
    }

    for (int i = 0; routes[i].uri_prefix; i++) {

        size_t len = strlen(routes[i].uri_prefix);

        if (hm->uri.len >= len &&
            strncmp(hm->uri.buf, routes[i].uri_prefix, len) == 0)
        {
            routes[i].handler(c, hm);
            return;
        }
    }

    mg_http_reply(c, 404, cors_headers,
                  "{\"code\":1,\"msg\":\"Not Found\"}\n");
}