cmake_minimum_required(VERSION 3.0)
project(btferret C)

set(CMAKE_C_STANDARD 11)

add_executable(btferret keymouse.c btlib.c)

# 构建后复制 keymouse.txt 到可执行文件目录
add_custom_command(TARGET btferret POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/keymouse.txt
        $<TARGET_FILE_DIR:btferret>/keymouse.txt
)
