#ifndef CONFIG_H
#define CONFIG_H

/*!
 * \brief 加载 JSON 配置文件
 * \param[in] path 配置文件路径
 * \return 0 成功，-1失败
 */
int config_load(const char *path);

#endif // CONFIG_H