# TuyaOpen 应用的构建配置：在 host-t5/ 目录下跑 tos.py build。
# 游戏核心和转好的素材从 ../core 拿；素材在配置阶段先转一遍。
set(APP_PATH ${CMAKE_CURRENT_LIST_DIR})
get_filename_component(APP_NAME ${APP_PATH} NAME)
get_filename_component(DF_ROOT ${APP_PATH}/.. ABSOLUTE)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
execute_process(COMMAND ${Python3_EXECUTABLE} ${DF_ROOT}/tools/png2c.py RESULT_VARIABLE DF_PNG_RET)
if(NOT DF_PNG_RET EQUAL 0)
  message(FATAL_ERROR "tools/png2c.py 失败")
endif()
execute_process(COMMAND ${Python3_EXECUTABLE} ${DF_ROOT}/tools/font2c.py RESULT_VARIABLE DF_FONT_RET)
if(NOT DF_FONT_RET EQUAL 0)
  message(FATAL_ERROR "tools/font2c.py 失败")
endif()

aux_source_directory(${APP_PATH}/src APP_SRCS)
aux_source_directory(${DF_ROOT}/core/src DF_CORE_SRCS)
aux_source_directory(${DF_ROOT}/core/data DF_CORE_SRCS)
list(APPEND APP_SRCS ${DF_CORE_SRCS} ${DF_ROOT}/core/gen/assets.c ${DF_ROOT}/core/gen/font.c)

add_library(${EXAMPLE_LIB})
target_sources(${EXAMPLE_LIB} PRIVATE ${APP_SRCS})
target_include_directories(${EXAMPLE_LIB} PUBLIC ${DF_ROOT}/core/include ${DF_ROOT}/core/gen)
target_compile_options(${EXAMPLE_LIB} PRIVATE -O2)
# DF_SHOTS=1 tos.py build：出调试固件，开机挨张图截屏从串口吐出来（见 src/main.c）
if(DEFINED ENV{DF_SHOTS})
  target_compile_definitions(${EXAMPLE_LIB} PRIVATE DF_BOARD_SHOTS=1)
endif()
