# 电脑版的构建。板子上的构建走 TuyaOpen，见 host-t5/。
cmake_minimum_required(VERSION 3.16)
project(duck_frontier_t5 C)
set(CMAKE_C_STANDARD 99)
add_compile_options(-Wall -Wextra -O2)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
file(GLOB_RECURSE DF_PNGS ${CMAKE_SOURCE_DIR}/assets/img/*.png)
add_custom_command(
  OUTPUT ${CMAKE_SOURCE_DIR}/core/gen/assets.c ${CMAKE_SOURCE_DIR}/core/gen/assets.h
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/png2c.py
  DEPENDS ${DF_PNGS} ${CMAKE_SOURCE_DIR}/tools/png2c.py
  COMMENT "PNG → C")
file(GLOB DF_TEXT_SRCS ${CMAKE_SOURCE_DIR}/core/src/*.c ${CMAKE_SOURCE_DIR}/core/data/*.c)
add_custom_command(
  OUTPUT ${CMAKE_SOURCE_DIR}/core/gen/font.c ${CMAKE_SOURCE_DIR}/core/gen/font.h
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/font2c.py
  DEPENDS ${DF_TEXT_SRCS} ${CMAKE_SOURCE_DIR}/tools/font2c.py ${CMAKE_SOURCE_DIR}/assets/font/fusion-pixel-12px-zh_hans.woff2
  COMMENT "字体 → C")

file(GLOB DF_CORE_SRCS ${CMAKE_SOURCE_DIR}/core/src/*.c ${CMAKE_SOURCE_DIR}/core/data/*.c)
add_library(dfcore STATIC ${DF_CORE_SRCS} ${CMAKE_SOURCE_DIR}/core/gen/assets.c ${CMAKE_SOURCE_DIR}/core/gen/font.c)
target_include_directories(dfcore PUBLIC core/include core/gen)

add_executable(df host-sdl/main.c)
target_link_libraries(df dfcore)
find_package(SDL2 QUIET)
if(SDL2_FOUND)
  target_compile_definitions(df PRIVATE DF_HAVE_SDL)
  target_link_libraries(df SDL2::SDL2)
else()
  message(STATUS "没找到 SDL2：电脑版只能 --shot 截图")
endif()

# 剧情脚本全跑一遍，见 tools/story-test/main.c
add_executable(storytest tools/story-test/main.c)
target_link_libraries(storytest dfcore)
add_executable(mapcheck tools/map-check/main.c)
target_link_libraries(mapcheck dfcore)
add_executable(mapshot tools/map-shot/main.c)
target_link_libraries(mapshot dfcore)
