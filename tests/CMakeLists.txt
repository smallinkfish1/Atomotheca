# ============================================================
#  tests/CMakeLists.txt
#  第 27 天：数据层单元测试（CTest）
#
#  原则：测试只链纯数据源文件（chemistry/*.cpp + data/crystal*.cpp），
#  不链 glad / glfw / imgui / OpenGL —— 没有窗口、没有显卡也能跑，
#  CI 的 Linux job 和本地沙箱都用同一条命令：
#
#    cmake --build build
#    ctest --test-dir build --output-on-failure
#
#  MV_SOURCE_DIR 编译进测试可执行文件：测试直接读 assets/data/*.json，
#  不依赖运行时工作目录（从 build/ 或项目根运行都一样）。
# ============================================================

add_library(mv_data STATIC
    ${CMAKE_SOURCE_DIR}/src/chemistry/element_database.cpp
    ${CMAKE_SOURCE_DIR}/src/chemistry/aufbau_order.cpp
    ${CMAKE_SOURCE_DIR}/src/chemistry/electron_config.cpp
    ${CMAKE_SOURCE_DIR}/src/chemistry/transition.cpp
    ${CMAKE_SOURCE_DIR}/src/data/crystal.cpp
    ${CMAKE_SOURCE_DIR}/src/data/crystal_loader.cpp
)
target_include_directories(mv_data PUBLIC
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/external/json   # nlohmann/json 单头文件
)

add_executable(test_element test_element.cpp)
target_link_libraries(test_element PRIVATE mv_data)
target_compile_definitions(test_element PRIVATE MV_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

add_executable(test_crystal test_crystal.cpp)
target_link_libraries(test_crystal PRIVATE mv_data)
target_compile_definitions(test_crystal PRIVATE MV_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

# 第 28 天：chemistry 引擎数据层（schema v2 加载/校验/规则计算）
add_executable(test_chemistry test_chemistry.cpp)
target_link_libraries(test_chemistry PRIVATE mv_data)
target_compile_definitions(test_chemistry PRIVATE MV_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

# 保留的命令层纯逻辑（app/command* / app/mode*）：只链纯逻辑 + mv_data，不链 ImGui / GLFW / glad
add_executable(test_command
    test_command.cpp
    ${CMAKE_SOURCE_DIR}/src/app/command.cpp
    ${CMAKE_SOURCE_DIR}/src/app/command_table.cpp
    ${CMAKE_SOURCE_DIR}/src/app/mode.cpp
    ${CMAKE_SOURCE_DIR}/src/orbital/shape.cpp
    ${CMAKE_SOURCE_DIR}/src/orbital/cloud.cpp
)
target_include_directories(test_command PRIVATE ${CMAKE_SOURCE_DIR}/external/glm)
target_link_libraries(test_command PRIVATE mv_data)
target_compile_definitions(test_command PRIVATE
    MV_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    APP_VERSION="${MV_VERSION_STRING}"
)

add_executable(test_mode
    test_mode.cpp
    ${CMAKE_SOURCE_DIR}/src/app/mode.cpp
)
target_include_directories(test_mode PRIVATE ${CMAKE_SOURCE_DIR}/src)

# W0 最小区域布局树（T2-01）：纯逻辑，不链 ImGui / GLFW / glad / GL
add_executable(test_layout
    test_layout.cpp
    ${CMAKE_SOURCE_DIR}/src/app/layout.cpp
)
target_include_directories(test_layout PRIVATE ${CMAKE_SOURCE_DIR}/src)

# W1-03：编辑器元数据表 + 最小主题（纯逻辑，不链 ImGui / GLFW / glad / GL）
add_executable(test_editor_registry
    test_editor_registry.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/editor_registry.cpp
)
target_include_directories(test_editor_registry PRIVATE ${CMAKE_SOURCE_DIR}/src)

# W1-02：工作区模型（纯逻辑，只链 workspace_model.cpp + layout.cpp，不链 ImGui / GLFW / glad / GL）
add_executable(test_workspace
    test_workspace_model.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/workspace_model.cpp
    ${CMAKE_SOURCE_DIR}/src/app/layout.cpp
)
target_include_directories(test_workspace PRIVATE ${CMAKE_SOURCE_DIR}/src)

# W0 T2-03/T2-04：视口坐标换算 + 拾取往返（纯逻辑，只含头文件 + glm，不链 ImGui / GLFW / GL）
add_executable(test_viewport test_viewport.cpp)
target_include_directories(test_viewport PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/external/glm
)

add_test(NAME element_data COMMAND test_element)
add_test(NAME crystal_data COMMAND test_crystal)
add_test(NAME chemistry_data COMMAND test_chemistry)
add_test(NAME command COMMAND test_command)
add_test(NAME mode COMMAND test_mode)
add_test(NAME layout COMMAND test_layout)
add_test(NAME workspace COMMAND test_workspace)
add_test(NAME editor_registry COMMAND test_editor_registry)
add_test(NAME viewport COMMAND test_viewport)
