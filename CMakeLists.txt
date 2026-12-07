cmake_minimum_required(VERSION 3.15)
project(TelemetryLogViewer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_IMPLOT "Подключить библиотеку графиков ImPlot" ON)

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/imgui")
set(IMPLOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/implot")
set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")

set(IMGUI_SOURCES
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_win32.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp"
)

set(INCLUDE_DIRS
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)

if(ENABLE_IMPLOT)
    list(APPEND IMGUI_SOURCES
        "${IMPLOT_DIR}/implot.cpp"
        "${IMPLOT_DIR}/implot_items.cpp"
    )
    list(APPEND INCLUDE_DIRS "${IMPLOT_DIR}")
endif()

add_library(imgui_implot STATIC ${IMGUI_SOURCES})
target_include_directories(imgui_implot PUBLIC ${INCLUDE_DIRS})
if(MINGW)
    target_compile_options(imgui_implot PRIVATE -g0 -O2)
endif()

set(APP_SOURCES
    "${SRC_DIR}/main.cpp"
    "${SRC_DIR}/plot_channel.cpp"
    "${SRC_DIR}/plot_channel.h"
    "${SRC_DIR}/file_dialog.cpp"
    "${SRC_DIR}/file_dialog.h"
    "${SRC_DIR}/main_window.cpp"
    "${SRC_DIR}/main_window.h"
    "${SRC_DIR}/csv_saver.cpp"
    "${SRC_DIR}/csv_saver.h"
    "${SRC_DIR}/common.h"
    "${SRC_DIR}/data_generator.cpp"
    "${SRC_DIR}/data_generator.h"
    "${SRC_DIR}/log_parser.cpp"
    "${SRC_DIR}/log_parser.h"
    "${SRC_DIR}/gui_engine.h"
)

add_executable(${PROJECT_NAME} WIN32 ${APP_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE "${SRC_DIR}")

target_link_libraries(${PROJECT_NAME} PRIVATE
    imgui_implot
    opengl32
    gdi32
    user32
    dwmapi
    comdlg32
)

if(ENABLE_IMPLOT)
    target_compile_definitions(${PROJECT_NAME} PRIVATE USE_IMPLOT)
endif()

if(MINGW)
    string(TOUPPER "${CMAKE_BUILD_TYPE}" BUILD_TYPE_UPPER)

    if(NOT BUILD_TYPE_UPPER STREQUAL "DEBUG")
        target_link_options(${PROJECT_NAME} PRIVATE
            -static
            -static-libgcc
            -static-libstdc++
        )
    endif()
endif()
