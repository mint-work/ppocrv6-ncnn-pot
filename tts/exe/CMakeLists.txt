cmake_minimum_required(VERSION 3.20)
project(pot_tts_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(WIN32)
  add_compile_options(/W4 /utf-8)
endif()

if(NOT DEFINED SHERPA_ONNX_ROOT)
  message(FATAL_ERROR "SHERPA_ONNX_ROOT is required")
endif()

add_executable(pot_tts_engine pot_tts_engine.cpp)

target_include_directories(pot_tts_engine PRIVATE "${SHERPA_ONNX_ROOT}/include")
target_link_libraries(pot_tts_engine PRIVATE
  "${SHERPA_ONNX_ROOT}/lib/sherpa-onnx-cxx-api.lib"
  "${SHERPA_ONNX_ROOT}/lib/sherpa-onnx-c-api.lib"
  "${SHERPA_ONNX_ROOT}/lib/onnxruntime.lib"
)
