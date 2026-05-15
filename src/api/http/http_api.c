#include "http_handlers.h"

void http_api_start(int port) {
    struct mg_mgr mgr;
    mg_mgr_init(&mgr);

    char url[64];
    snprintf(url, sizeof(url), "http://0.0.0.0:%d", port);

    mg_http_listen(&mgr, url, http_router, NULL);  // 路由回调注册

    printf("HTTP API server listening on %s\n", url);

    for (;;) {
        mg_mgr_poll(&mgr, 100);
    }
}