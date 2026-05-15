#include "core/daemon.h"
#include "core/log.h"
#include "core/config.h"
#include "api/http/http_api.h"
#include <unistd.h>
#include <pthread.h>
#include "keymouse.h"

void *http_thread(void *arg) {
    http_api_start(*(int *)arg);
    return NULL;
}

void *keymouse_thread(void *arg) {
    keymouse_init();
    return NULL;
}

int main() {
    log_init();
    // config_load("/etc/device_daemon/hw_cap_default.json");

    // daemon_init(); // 调试阶段不后台

    pthread_t http_tid, keymouse_tid;
    int port = 8080;

    pthread_create(&http_tid, NULL, http_thread, &port);
    pthread_create(&keymouse_tid, NULL, keymouse_thread, &port);

    pthread_join(http_tid, NULL);
    pthread_join(keymouse_tid, NULL);
    return 0;
}