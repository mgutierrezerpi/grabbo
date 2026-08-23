cmake_minimum_required(VERSION 3.20)
project(musicdna VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MUSICDNA_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
set(MUSICDNA_SANITIZERS "" CACHE STRING "Comma-separated sanitizers: address,undefined,thread")
option(MUSICDNA_ENABLE_COVERAGE "Enable LLVM source-based coverage instrumentation" OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wshadow)
  if(MUSICDNA_WARNINGS_AS_ERRORS)
    add_compile_options(-Werror)
  endif()
  if(MUSICDNA_ENABLE_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
      message(FATAL_ERROR "MUSICDNA_ENABLE_COVERAGE requires Clang")
    endif()
    add_compile_options(-fprofile-instr-generate -fcoverage-mapping)
    add_link_options(-fprofile-instr-generate -fcoverage-mapping)
  endif()
  if(MUSICDNA_SANITIZERS)
    string(REPLACE "," ";" MUSICDNA_SANITIZER_LIST "${MUSICDNA_SANITIZERS}")
    foreach(sanitizer IN LISTS MUSICDNA_SANITIZER_LIST)
      if(NOT sanitizer MATCHES "^(address|undefined|thread)$")
        message(FATAL_ERROR "Unsupported MUSICDNA_SANITIZERS value: ${sanitizer}")
      endif()
      add_compile_options("-fsanitize=${sanitizer}" -fno-omit-frame-pointer)
      add_link_options("-fsanitize=${sanitizer}")
    endforeach()
  endif()
endif()

find_package(CURL REQUIRED)

add_library(musicdna_analysis
  src/analysis/infrastructure/native_track_analyzer.cpp
)
target_include_directories(musicdna_analysis PUBLIC src)

add_library(musicdna_audio
  src/audio/infrastructure/ffmpeg_audio_decoder.cpp
)
target_include_directories(musicdna_audio PUBLIC src)

add_library(musicdna_cache
  src/cache/infrastructure/filesystem_track_dna_cache.cpp
)
target_include_directories(musicdna_cache PUBLIC src)

add_library(musicdna_catalog
  src/catalog/infrastructure/deezer/deezer_client.cpp
  src/samples/infrastructure/deezer/deezer_sample_resolver.cpp
)
target_include_directories(musicdna_catalog PUBLIC src)
target_link_libraries(musicdna_catalog PUBLIC CURL::libcurl)

add_library(musicdna_boundary_json
  src/boundary/json/json_formatter.cpp
)
target_include_directories(musicdna_boundary_json PUBLIC src)

add_library(musicdna_track_analysis
  src/track_analysis/application/analyze_track_handler.cpp
)
target_include_directories(musicdna_track_analysis PUBLIC src)
target_link_libraries(musicdna_track_analysis
  PUBLIC musicdna_analysis musicdna_audio musicdna_cache musicdna_catalog musicdna_boundary_json)

add_executable(musicdna src/boundary/console/main.cpp)
target_link_libraries(musicdna PRIVATE musicdna_track_analysis musicdna_boundary_json)

file(GLOB_RECURSE MUSICDNA_CPP_FILES CONFIGURE_DEPENDS
  "${CMAKE_SOURCE_DIR}/src/*.cpp"
  "${CMAKE_SOURCE_DIR}/tests/*.cpp")
file(GLOB_RECURSE MUSICDNA_SOURCE_FILES CONFIGURE_DEPENDS
  ${MUSICDNA_CPP_FILES}
  "${CMAKE_SOURCE_DIR}/src/*.hpp")

find_program(CLANG_TIDY_EXECUTABLE NAMES clang-tidy
  HINTS /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin)
if(CLANG_TIDY_EXECUTABLE)
  set(CLANG_TIDY_EXTRA_ARGS)
  if(APPLE)
    execute_process(COMMAND xcrun --show-sdk-path OUTPUT_VARIABLE CMAKE_OSX_SYSROOT OUTPUT_STRIP_TRAILING_WHITESPACE)
    list(APPEND CLANG_TIDY_EXTRA_ARGS --extra-arg-before=-isysroot --extra-arg-before=${CMAKE_OSX_SYSROOT})
  endif()
  add_custom_target(lint
    COMMAND ${CLANG_TIDY_EXECUTABLE} -p ${CMAKE_BINARY_DIR} ${CLANG_TIDY_EXTRA_ARGS} ${MUSICDNA_CPP_FILES}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} COMMENT "Running clang-tidy" VERBATIM)
else()
  add_custom_target(lint COMMAND ${CMAKE_COMMAND} -E echo "clang-tidy is required; install it with: brew install llvm" COMMAND ${CMAKE_COMMAND} -E false VERBATIM)
endif()

find_program(CLANG_FORMAT_EXECUTABLE NAMES clang-format
  HINTS /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin)
if(CLANG_FORMAT_EXECUTABLE)
  add_custom_target(format-check
    COMMAND ${CLANG_FORMAT_EXECUTABLE} --dry-run --Werror ${MUSICDNA_SOURCE_FILES}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} COMMENT "Checking C++ formatting" VERBATIM)
else()
  add_custom_target(format-check COMMAND ${CMAKE_COMMAND} -E echo "clang-format is required; install it with: brew install llvm" COMMAND ${CMAKE_COMMAND} -E false VERBATIM)
endif()

find_program(CPPCHECK_EXECUTABLE NAMES cppcheck)
if(CPPCHECK_EXECUTABLE)
  add_custom_target(cppcheck
    COMMAND ${CPPCHECK_EXECUTABLE} --project=${CMAKE_BINARY_DIR}/compile_commands.json --enable=warning,performance,portability --error-exitcode=1
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} COMMENT "Running cppcheck" VERBATIM)
else()
  add_custom_target(cppcheck COMMAND ${CMAKE_COMMAND} -E echo "cppcheck is required; install it with: brew install cppcheck" COMMAND ${CMAKE_COMMAND} -E false VERBATIM)
endif()

find_program(IWYU_TOOL_EXECUTABLE NAMES iwyu_tool.py iwyu_tool)
if(IWYU_TOOL_EXECUTABLE)
  add_custom_target(iwyu
    COMMAND ${IWYU_TOOL_EXECUTABLE} -p ${CMAKE_BINARY_DIR} -- -Xiwyu --no_comments
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} COMMENT "Running Include-What-You-Use" VERBATIM)
else()
  add_custom_target(iwyu COMMAND ${CMAKE_COMMAND} -E echo "Include-What-You-Use is required; install it with: brew install include-what-you-use" COMMAND ${CMAKE_COMMAND} -E false VERBATIM)
endif()

include(CTest)
if(BUILD_TESTING)
  add_executable(musicdna_tests tests/native_analyzer_tests.cpp)
  target_link_libraries(musicdna_tests PRIVATE musicdna_analysis)
  add_test(NAME native_analyzer COMMAND musicdna_tests)
endif()
