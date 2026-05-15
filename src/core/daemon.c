#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "log.h"

/*!
 * \brief 守护进程化
 */
void daemon_init(void)
{
    pid_t pid = fork();
    if(pid > 0) exit(0);
    if(pid < 0) exit(-1);

    setsid();
    umask(0);
    chdir("/");

    log_info("守护进程启动成功");
}