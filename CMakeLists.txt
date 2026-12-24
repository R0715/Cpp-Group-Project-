cmake_minimum_required(VERSION 3.21)

project(PokemonBattleSimulator
    VERSION 1.0.0
    DESCRIPTION "宝可梦对战模拟器"
    LANGUAGES CXX
)

if(MSVC)
    add_compile_options(/utf-8)
endif()
# ── C++ 标准 ──────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Qt6 自动处理 MOC / UIC / RCC ──────────────────
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ── 查找 Qt6 包 ───────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Sql
    Widgets
)

# ── 源文件 ────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/checks.cpp
    src/review.cpp

    # 后端
    src/backend/type_chart.cpp
    src/backend/pokemon.cpp
    src/backend/move.cpp
    src/backend/item.cpp
    src/backend/trainer.cpp
    src/backend/battle.cpp
    src/backend/game_engine.cpp

    # 前端
    src/frontend/mainwindow.cpp
    src/frontend/menupage.cpp
    src/frontend/teameditpage.cpp
    src/frontend/battlepage.cpp
    src/frontend/switchdialog.cpp
    src/frontend/accountpage.cpp
)

# ── 头文件（让 MOC 处理 Q_OBJECT 宏）───────────────
set(HEADERS
    # 后端
    include/backend/type_chart.h
    include/backend/pokemon.h
    include/backend/move.h
    include/backend/item.h
    include/backend/trainer.h
    include/backend/battle.h
    include/backend/game_engine.h

    # 前端
    include/frontend/mainwindow.h
    include/frontend/menupage.h
    include/frontend/teameditpage.h
    include/frontend/battlepage.h
    include/frontend/switchdialog.h
    include/frontend/accountpage.h
)

# ── 可执行文件 ────────────────────────────────────
qt_add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
)

# ── 链接 Qt 库 ────────────────────────────────────
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Sql
    Qt6::Widgets
)

# ── 头文件搜索路径 ────────────────────────────────
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/backend
    ${CMAKE_SOURCE_DIR}/include/frontend
)

# ── 编译选项 ──────────────────────────────────────
target_compile_definitions(${PROJECT_NAME} PRIVATE
    QT_DISABLE_DEPRECATED_BEFORE=0x060000
)

# ── Windows 控制台 ─────────────────────────────────
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
endif()
