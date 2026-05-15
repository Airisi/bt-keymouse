#ifndef SYSTEM_H
#define SYSTEM_H

#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

    typedef struct {
        float freq_mhz;
        float load;
    } system_cpu_info_t;

    /*! 获取系统时间 */
    int system_get_time(time_t *t);

    /*! 设置系统时间 */
    int system_set_time(time_t t);

    /*! 获取 CPU 信息 */
    int system_get_cpu_info(system_cpu_info_t *cpu);

    /*! 获取系统温度 */
    int system_get_temp(float *temp);

#ifdef __cplusplus
}
#endif

#endif // SYSTEM_H