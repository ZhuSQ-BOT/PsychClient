cmake_minimum_required(VERSION 3.16)
project(PsychClient VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Core Gui Widgets Network WebSockets Charts
)

# 显式列出所有源文件，避免 GLOB 问题
set(SOURCES
    src/main.cpp
    src/network/tcp_client.cpp
    src/ui/admin_page.cpp
    src/ui/appointment_page.cpp
    src/ui/assessment_page.cpp
    src/ui/chat_page.cpp
    src/ui/counselor_page.cpp
    src/ui/forum_page.cpp
    src/ui/history_page.cpp
    src/ui/login_window.cpp
    src/ui/main_window.cpp
    src/ui/profile_page.cpp
    src/ui/resource_page.cpp
    src/ui/scale_card_widget.cpp
    src/ui/scale_editor_dialog.cpp
    src/ui/scale_manager_dialog.cpp
    src/ui/task_detail_dialog.cpp
    src/utils/auth_manager.cpp
    src/utils/style_helper.cpp
)

set(HEADERS
    include/message.h
    include/protocol.h
    include/network/tcp_client.h
    include/ui/admin_page.h
    include/ui/appointment_page.h
    include/ui/assessment_page.h
    include/ui/chat_page.h
    include/ui/counselor_page.h
    include/ui/forum_page.h
    include/ui/history_page.h
    include/ui/login_window.h
    include/ui/main_window.h
    include/ui/profile_page.h
    include/ui/resource_page.h
    include/ui/scale_card_widget.h
    include/ui/scale_editor_dialog.h
    include/ui/scale_manager_dialog.h
    include/ui/task_detail_dialog.h
    include/utils/auth_manager.h
    include/utils/style_helper.h
)

file(GLOB_RECURSE UI_FILES "src/ui/*.ui")

add_executable(psych_client ${SOURCES} ${HEADERS} ${UI_FILES})

target_include_directories(psych_client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(psych_client PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::WebSockets
    Qt6::Charts
)
