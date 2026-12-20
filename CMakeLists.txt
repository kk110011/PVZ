# ============================================================================
#  CMakeLists.txt —— 项目根配置
#  植物大战僵尸（简化版）· C++20 + SFML 3
#
#  【分工】
#  根配置只放"全局开关"（C++ 标准、产物目录）；
#  具体的可执行文件 target 定义在 src/CMakeLists.txt。
#
#  【怎么构建】必须走预设，不能直接 cmake .：
#      cmake --preset msvc-x64      # 配置（读取 CMakePresets.json，加载 vcpkg 工具链）
#      cmake --build --preset debug # 构建
#      .\build\bin\Debug\pvz.exe    # 运行
#  直接 cmake . 不会加载 vcpkg 工具链 => find_package(SFML) 失败。
# ============================================================================

cmake_minimum_required(VERSION 3.30)

project(PVZ
    VERSION     0.1.0
    DESCRIPTION "植物大战僵尸（简化版）"
    LANGUAGES   CXX
)

# C++20：后面会用到 std::optional、std::erase_if、constexpr 容器等
set(CMAKE_CXX_STANDARD          20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS        OFF)

# 统一产物位置：build/bin/<Debug|Release>/pvz.exe
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

add_subdirectory(src)
