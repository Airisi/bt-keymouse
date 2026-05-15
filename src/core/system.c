#include "system.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>

/*! 获取系统时间 */
int system_get_time(time_t *t) {
    if (!t) return -1;
    *t = time(NULL);
    return 0;
}

/*! 设置系统时间 */
int system_set_time(time_t t) {
    struct timespec ts;
    ts.tv_sec = t;
    ts.tv_nsec = 0;
    return clock_settime(CLOCK_REALTIME, &ts);
}

/*! 获取 CPU 频率和负载 */
int system_get_cpu_info(system_cpu_info_t *cpu) {
    if (!cpu) return -1;

    // CPU 频率
    FILE *f = fopen("sudo /sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_cur_freq", "r");
    if (f) {
        unsigned long freq_khz = 0;
        if (fscanf(f, "%lu", &freq_khz) == 1) {
            cpu->freq_mhz = freq_khz / 1000.0f;
        } else {
            cpu->freq_mhz = 0.0f;
        }
        fclose(f);
    } else {
        cpu->freq_mhz = 0.0f;
    }

    // CPU 负载
    static unsigned long last_idle = 0, last_total = 0;

    f = fopen("/proc/stat", "r");
    if (!f) {
        cpu->load = 0.0f;
        return 0;
    }

    char buf[256];
    if (!fgets(buf, sizeof(buf), f)) {
        fclose(f);
        cpu->load = 0.0f;
        return 0;
    }
    fclose(f);

    unsigned long user, nice, system, idle, iowait, irq, softirq, steal;
    if (sscanf(buf, "cpu %lu %lu %lu %lu %lu %lu %lu %lu",
               &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal) < 4) {
        cpu->load = 0.0f;
        return 0;
    }

    unsigned long total = user + nice + system + idle + iowait + irq + softirq + steal;
    unsigned long total_diff = total - last_total;
    unsigned long idle_diff = idle - last_idle;
    last_total = total;
    last_idle = idle;

    if (total_diff == 0)
        cpu->load = 0.0f;
    else
        cpu->load = 100.0f * (1.0f - ((float)idle_diff / total_diff));

    return 0;
}

/*! 获取系统温度 */
int system_get_temp(float *temp) {
    if (!temp) return -1;

    FILE *f = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (!f) {
        *temp = 0.0f;
        return -1;
    }

    int t_milli = 0;
    if (fscanf(f, "%d", &t_milli) == 1) {
        *temp = t_milli / 1000.0f;
    } else {
        *temp = 0.0f;
    }

    fclose(f);
    return 0;
}