cmake_minimum_required(VERSION 3.20)

project(UR5_DigitalTwin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# =============================================================
# 1. Dependencies: Qt6
# =============================================================
message(STATUS "Searching for Qt6...")
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets 3DCore 3DExtras 3DRender 3DInput)

# =============================================================
# 2. Dependencies: Boost (via vcpkg)
# =============================================================
message(STATUS "Searching for Boost...")
find_package(Boost REQUIRED COMPONENTS system thread)

# =============================================================
# 3. Subproject: ur_rtde
# =============================================================
message(STATUS "Configuring ur_rtde from source...")

set(UR_RTDE_BUILD_PYTHON OFF CACHE BOOL "" FORCE)
set(UR_RTDE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(UR_RTDE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(UR_RTDE_BUILD_DOC OFF CACHE BOOL "" FORCE)

add_subdirectory(3rdparty/ur_rtde)

# =============================================================
# 4. Main app
# =============================================================
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(PROJECT_SOURCES
    src/app/main.cpp
    src/app/digital_twin_window.h
    src/app/digital_twin_window.cpp
    src/comm/robot_control_interface.h
    src/comm/robot_control_interface.cpp
    src/comm/robot_monitor_thread.cpp
    src/comm/robot_monitor_thread.h
    src/comm/rtde_client_wrapper.cpp
    src/comm/rtde_client_wrapper.h
    src/config/robot_config_loader.cpp
    src/config/robot_config_loader.h
    src/model/calibration_store.cpp
    src/model/calibration_store.h
    src/model/joint_data_adapter.cpp
    src/model/joint_data_adapter.h
    src/model/joint_state.h
    src/model/trajectory_recorder.h
    src/model/trajectory_recorder.cpp
    src/view/robot_entity_factory.cpp
    src/view/robot_entity_factory.h
    src/view/robot_scene_controller.cpp
    src/view/robot_scene_controller.h
)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})
target_include_directories(${PROJECT_NAME} PRIVATE src)

# =============================================================
# 5. Link libraries
# =============================================================
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::3DCore
    Qt6::3DExtras
    Qt6::3DRender
    Qt6::3DInput
    ur_rtde::rtde
)

# set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE ON)
