# Test suite CMakeLists.txt

# Enable testing
enable_testing()

# Download and configure Google Test
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.15.2
  URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
)

# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Bitmap tests - build independently without main project dependencies
add_executable(bitmap_test
  bitmap_test.cpp
  ${CMAKE_SOURCE_DIR}/lib/pmdreader/bitmap.cpp
)

# Include only what we need for bitmap tests
target_include_directories(bitmap_test PRIVATE
  ${CMAKE_SOURCE_DIR}/lib/pmdreader
  ${CMAKE_SOURCE_DIR}/lib/utgraphicsutil
)

target_link_libraries(bitmap_test PRIVATE
  GTest::gtest_main
)

# Add test to CTest
include(GoogleTest)
gtest_discover_tests(bitmap_test)

# DebugGL tests - build with stubbed OpenGL/GLFW headers
add_executable(debuggl_test
  debuggl_test.cpp
  ${CMAKE_SOURCE_DIR}/lib/utgraphicsutil/debuggl.cc
)

target_include_directories(debuggl_test PRIVATE
  ${CMAKE_SOURCE_DIR}/lib/utgraphicsutil
  ${CMAKE_SOURCE_DIR}/tests/stubs
)

target_link_libraries(debuggl_test PRIVATE
  GTest::gtest_main
)

gtest_discover_tests(debuggl_test)

# GUI tests - build with stubbed OpenGL/GLFW headers and GLM
add_executable(gui_test
  gui_test.cpp
  ${CMAKE_SOURCE_DIR}/src/procedure_geometry.cc
  ${CMAKE_SOURCE_DIR}/src/gui.cc
  ${CMAKE_SOURCE_DIR}/src/performance_run.cc
)

# Find GLM
find_package(PkgConfig)
if(PkgConfig_FOUND)
  pkg_check_modules(GLM glm)
endif()

target_include_directories(gui_test BEFORE PRIVATE
  ${CMAKE_SOURCE_DIR}/tests/stubs
)

target_include_directories(gui_test PRIVATE
  ${CMAKE_SOURCE_DIR}/src
  ${CMAKE_SOURCE_DIR}/lib/pmdreader
  ${CMAKE_SOURCE_DIR}/lib/utgraphicsutil
  ${CMAKE_SOURCE_DIR}/lib
)

target_include_directories(gui_test SYSTEM PRIVATE
  ${GLM_INCLUDE_DIRS}
)

target_compile_definitions(gui_test PRIVATE
  GLM_ENABLE_EXPERIMENTAL
)

target_link_libraries(gui_test PRIVATE
  GTest::gtest_main
)

gtest_discover_tests(gui_test)

# DebugOverlay data/formatting/geometry tests
add_executable(debug_overlay_test
  debug_overlay_test.cpp
  debug_log_test.cpp
  ${CMAKE_SOURCE_DIR}/src/debug_log.cc
  ${CMAKE_SOURCE_DIR}/src/debug_overlay_data.cc
)

target_include_directories(debug_overlay_test PRIVATE
  ${CMAKE_SOURCE_DIR}/src
)

target_include_directories(debug_overlay_test SYSTEM PRIVATE
  ${GLM_INCLUDE_DIRS}
)

target_link_libraries(debug_overlay_test PRIVATE
  GTest::gtest_main
)

gtest_discover_tests(debug_overlay_test)

# DebugOverlay GL renderer tests with stubbed OpenGL/RenderPass
add_executable(debug_overlay_gl_test
  debug_overlay_gl_test.cpp
  ${CMAKE_SOURCE_DIR}/src/debug_overlay.cc
  ${CMAKE_SOURCE_DIR}/src/debug_overlay_data.cc
)

target_include_directories(debug_overlay_gl_test BEFORE PRIVATE
  ${CMAKE_SOURCE_DIR}/tests/stubs
)

target_include_directories(debug_overlay_gl_test PRIVATE
  ${CMAKE_SOURCE_DIR}/src
  ${CMAKE_SOURCE_DIR}/lib/utgraphicsutil
  ${CMAKE_SOURCE_DIR}/lib
)

target_include_directories(debug_overlay_gl_test SYSTEM PRIVATE
  ${GLM_INCLUDE_DIRS}
)

target_compile_definitions(debug_overlay_gl_test PRIVATE
  GLM_ENABLE_EXPERIMENTAL
)

target_link_libraries(debug_overlay_gl_test PRIVATE
  GTest::gtest_main
)

gtest_discover_tests(debug_overlay_gl_test)

# Code coverage configuration (for gcov/lcov)
# Support both "Coverage" and "Debug-Coverage" build types
if(CMAKE_BUILD_TYPE MATCHES "Coverage")
  if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(bitmap_test PRIVATE --coverage -fprofile-arcs -ftest-coverage)
    target_link_options(bitmap_test PRIVATE --coverage)
    target_compile_options(debuggl_test PRIVATE --coverage -fprofile-arcs -ftest-coverage)
    target_link_options(debuggl_test PRIVATE --coverage)
    target_compile_options(gui_test PRIVATE --coverage -fprofile-arcs -ftest-coverage)
    target_link_options(gui_test PRIVATE --coverage)
    target_compile_options(debug_overlay_test PRIVATE --coverage -fprofile-arcs -ftest-coverage)
    target_link_options(debug_overlay_test PRIVATE --coverage)
    target_compile_options(debug_overlay_gl_test PRIVATE --coverage -fprofile-arcs -ftest-coverage)
    target_link_options(debug_overlay_gl_test PRIVATE --coverage)
  endif()
endif()
