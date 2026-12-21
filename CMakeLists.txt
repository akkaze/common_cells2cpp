cmake_minimum_required(VERSION 3.16)
project(common_cells2cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_program(VERILATOR_EXECUTABLE verilator REQUIRED)
execute_process(
  COMMAND ${VERILATOR_EXECUTABLE} -getenv VERILATOR_ROOT
  OUTPUT_VARIABLE VERILATOR_ROOT
  OUTPUT_STRIP_TRAILING_WHITESPACE
)
find_package(verilator HINTS ${VERILATOR_ROOT} REQUIRED)

set(CC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/common_cells)
set(WRAP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/verif/wrappers)
set(VL_ARGS
  --assert -Wall
  -Wno-DECLFILENAME -Wno-UNUSEDSIGNAL -Wno-UNUSEDPARAM
  -Wno-WIDTHTRUNC -Wno-WIDTHEXPAND -Wno-SYNCASYNCNET
  -Wno-PINCONNECTEMPTY -Wno-GENUNNAMED -Wno-UNOPTFLAT
)

enable_testing()

function(add_vtb NAME TOP TB_SRC)
  cmake_parse_arguments(V "" "" "SOURCES;VERILATOR_ARGS" ${ARGN})
  add_executable(${NAME} ${TB_SRC})
  target_include_directories(${NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/verif/common
  )
  verilate(${NAME}
    SOURCES ${V_SOURCES}
    TOP_MODULE ${TOP}
    PREFIX V${TOP}
    VERILATOR_ARGS ${VL_ARGS} -I${CC_DIR}/include ${V_VERILATOR_ARGS}
  )
  add_test(NAME ${NAME} COMMAND ${NAME})
endfunction()

add_vtb(tb_cc_counter cc_counter_wrap
  verif/tb/tb_cc_counter.cpp
  SOURCES ${CC_DIR}/src/cc_delta_counter.sv
          ${CC_DIR}/src/cc_counter.sv
          ${WRAP_DIR}/cc_counter_wrap.sv)

add_vtb(tb_cc_stream_arbiter cc_stream_arbiter_wrap
  verif/tb/tb_cc_stream_arbiter.cpp
  SOURCES ${CC_DIR}/src/cc_pkg.sv
          ${CC_DIR}/src/cc_lzc.sv
          ${CC_DIR}/src/cc_rr_arb_tree.sv
          ${CC_DIR}/src/cc_stream_arbiter.sv
          ${WRAP_DIR}/cc_stream_arbiter_wrap.sv)

add_vtb(tb_cc_stream_demux cc_stream_demux_wrap
  verif/tb/tb_cc_stream_demux.cpp
  SOURCES ${CC_DIR}/src/cc_stream_demux.sv
          ${WRAP_DIR}/cc_stream_demux_wrap.sv)
