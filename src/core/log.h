#ifndef LOG_H
#define LOG_H

/*!
 * \brief 日志初始化
 */
void log_init(void);

/*!
 * \brief 输出信息日志
 */
void log_info(const char *fmt, ...);

/*!
 * \brief 输出错误日志
 */
void log_error(const char *fmt, ...);

#endif // LOG_H