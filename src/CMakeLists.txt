# ============================================================================
#  src/CMakeLists.txt —— 定义 pvz 可执行文件 target
# ============================================================================

add_executable(pvz
    main.cpp
    game.cpp
)


# ---- 找 SFML（vcpkg 装的是 3.0.x） -----------------------------------------
# CONFIG     -> 用 SFML 自带的 Config 文件（vcpkg 工具链会重定向到 build/vcpkg_installed）
# REQUIRED   -> 找不到立刻报错
# COMPONENTS -> 声明要用的模块；SFML 3 的导入 target 是 SFML::Graphics 这种带 "::" 的名字
#               （SFML 2.x 是 sfml-graphics 小写，网上旧教程很多是 2.x 的）
find_package(SFML 3 CONFIG REQUIRED COMPONENTS Graphics Window System)

target_link_libraries(pvz PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
)


# ---- 编译选项 --------------------------------------------------------------
if (MSVC)
    target_compile_options(pvz PRIVATE
        /W4              # 警告等级 4
        /permissive-     # 严格标准符合模式，向标准 C++ 靠拢
        /utf-8           # 源码和执行字符集都用 UTF-8（中文注释/字符串不乱码）
        /Zc:__cplusplus  # 让 __cplusplus 报告真实的 C++ 标准值
    )
else()
    target_compile_options(pvz PRIVATE -Wall -Wextra -Wpedantic)
endif()
