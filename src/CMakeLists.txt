SET(pwd ${CMAKE_CURRENT_LIST_DIR})

SET(src "")
AUX_SOURCE_DIRECTORY(${pwd} src)
add_executable(memecraft ${src})
target_compile_definitions(memecraft PRIVATE MEMECRAFT_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
message(STATUS "memecraft added ${src}")

target_link_libraries(memecraft ${stdgl_libraries})
FIND_PACKAGE(JPEG REQUIRED)
TARGET_LINK_LIBRARIES(memecraft ${JPEG_LIBRARIES})
