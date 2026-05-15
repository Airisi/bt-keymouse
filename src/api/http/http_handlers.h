#pragma once
#include "../../thirdparty/mongoose.h"
#include "../../thirdparty/cJSON.h"

#include "system.h"
#include "keymouse.h"

/*! HTTP API 路由定义 */
#define API_SYSTEM         "/api/v1/system"
#define API_KEYMOUSE       "/api/v1/keymouse"

/*! HTTP 路由 */
void http_router(struct mg_connection *c, int ev, void *ev_data);

/*! 系统信息模块 */
void system_handler(struct mg_connection *c, struct mg_http_message *hm);

/*! 鼠标按键 模块 */
void keymouse_handler(struct mg_connection *c, struct mg_http_message *hm);

extern const char *cors_headers;
