#include <stdio.h>
#include <stdlib.h>
#include "log.h"
#include "../thirdparty/cJSON.h"

/*!
 * \brief 加载 JSON 配置
 * \param[in] path 配置文件路径
 * \return 0 成功，-1失败
 */
int config_load(const char *path)
{
    FILE *fp = fopen(path, "r");
    if(!fp) return -1;

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    char *buf = malloc(size+1);
    fread(buf,1,size,fp);
    buf[size] = 0;
    fclose(fp);

    cJSON *json = cJSON_Parse(buf);
    free(buf);
    if(!json) return -1;

    log_info("配置加载成功");
    cJSON_Delete(json);
    return 0;
}