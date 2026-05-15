cmake_minimum_required(VERSION 3.0)
project(btferret C)

set(CMAKE_C_STANDARD 11)

set(SRC_FILES
        # 主入口
        src/main.c

        # Core 框架
        src/core/daemon.c
        src/core/log.c
        src/core/config.c
        src/core/system.c
        src/core/keymouse.c

        # HTTP API
        src/api/http/http_api.c
        src/api/http/http_router.c
        src/api/http/http_system.c
        src/api/http/http_keymouse.c

        # Third-party 库
        src/thirdparty/mongoose.c
        src/thirdparty/cJSON.c
        src/thirdparty/btlib.c
)

add_executable(${PROJECT_NAME} ${SRC_FILES})

target_include_directories(${PROJECT_NAME} PRIVATE
        src
        src/api/http
        src/core
        src/service
        src/thirdparty
)

# 构建后复制 keymouse.txt 到可执行文件目录
add_custom_command(TARGET btferret POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/src/core/keymouse.txt
        $<TARGET_FILE_DIR:btferret>/src/core/keymouse.txt
)
