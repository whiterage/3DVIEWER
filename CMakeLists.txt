# src/CMakeLists.txt
cmake_minimum_required(VERSION 3.16)
project(3dviewer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Правильный паттерн поиска Qt: сначала QT (для версии), затем Qt${QT_VERSION_MAJOR}
find_package(QT NAMES Qt6 Qt5 REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets REQUIRED)

# Предупреждения
if(MSVC)
  add_compile_options(/W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()

# GCOV support (для coverage отчетов)
option(ENABLE_COVERAGE "Enable coverage reporting" OFF)
if(ENABLE_COVERAGE)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(--coverage -fprofile-arcs -ftest-coverage)
    add_link_options(--coverage)
    message(STATUS "Coverage reporting enabled")
  endif()
endif()

# ====== CORE (модель + контроллер) ======
add_library(viewer_core
  model/mesh.cpp
  model/obj_loader.cpp
  model/transform.cpp
  model/model.cpp
  controller/controller.cpp
  model/stl_loader.cpp
)
target_include_directories(viewer_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(viewer_core PUBLIC Qt${QT_VERSION_MAJOR}::Widgets)

# ====== APP (виды + main) ======
add_executable(3dviewer
  app/main.cpp
  view/render_widget.cpp
  view/main_window.cpp
  view/gif_recorder.cpp
)
target_include_directories(3dviewer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(3dviewer PRIVATE viewer_core Qt${QT_VERSION_MAJOR}::Widgets)

# giflib для записи GIF
find_library(GIF_LIBRARY gif)
find_path(GIF_INCLUDE_DIR gif_lib.h PATHS /opt/homebrew/include /usr/local/include /usr/include)
if(GIF_LIBRARY AND GIF_INCLUDE_DIR)
  target_include_directories(3dviewer PRIVATE ${GIF_INCLUDE_DIR})
  target_link_libraries(3dviewer PRIVATE ${GIF_LIBRARY})
  message(STATUS "Found giflib: ${GIF_LIBRARY}")
  message(STATUS "Found giflib headers: ${GIF_INCLUDE_DIR}")
else()
  message(WARNING "giflib not found, GIF recording may not work")
endif()

# ---- Копируем модели в build/models ----
file(GLOB MODEL_FILES
  "${CMAKE_CURRENT_SOURCE_DIR}/models/*.obj"
  "${CMAKE_CURRENT_SOURCE_DIR}/models/*.stl"
)

add_custom_target(copy_models ALL
  COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/models"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${MODEL_FILES} "${CMAKE_BINARY_DIR}/models"
  COMMENT "Copying OBJ models to build/models"
)

add_dependencies(3dviewer copy_models)

# ---- meshgen tool ----
add_executable(meshgen tools/meshgen.cpp)

# ===== Tests (GoogleTest via FetchContent) =====
include(FetchContent)
set(gtest_disable_pthreads ON CACHE BOOL "" FORCE)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(unit_tests
  tests/test_obj_loader.cpp
  tests/test_mesh.cpp
  tests/test_transform.cpp
  tests/test_stl_loader.cpp
)
target_include_directories(unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(unit_tests PRIVATE viewer_core GTest::gtest_main)

# GCOV для тестов
if(ENABLE_COVERAGE)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(unit_tests PRIVATE --coverage -fprofile-arcs -ftest-coverage)
    target_link_options(unit_tests PRIVATE --coverage)
  endif()
endif()

include(GoogleTest)
gtest_discover_tests(unit_tests)