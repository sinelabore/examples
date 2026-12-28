# Gear shifting: a state machine in C that chooses the gear from the speed.
#
#   cmake -S . -B build
#   cmake --build build
#   ./build/gear_shifting          (Windows: build\Debug\gear_shifting.exe)
#
# The generated code (gear_shifting.c/.h, _ext.h, _dbg.h) is part of the
# example, so it builds without the code generator. To generate it again from
# gear_shifting.xml after a change to the model, name the folder of
# codegen.jar:
#
#   cmake -S . -B build -DCODEGEN_PATH=/path/to/sinelabore
#
# or set the environment variable CODEGEN_PATH.
cmake_minimum_required(VERSION 3.16)
project(gear_shifting C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# the timer service behind after(): lib/timer_service of the examples
set(TIMER_SERVICE "${CMAKE_CURRENT_SOURCE_DIR}/../../lib/timer_service"
    CACHE PATH "Folder of timer_service.c and timer_service.h")

if(NOT CODEGEN_PATH AND DEFINED ENV{CODEGEN_PATH})
  set(CODEGEN_PATH "$ENV{CODEGEN_PATH}")
endif()

set(GENERATED
  ${CMAKE_CURRENT_SOURCE_DIR}/gear_shifting.c
  ${CMAKE_CURRENT_SOURCE_DIR}/gear_shifting.h
  ${CMAKE_CURRENT_SOURCE_DIR}/gear_shifting_ext.h
  ${CMAKE_CURRENT_SOURCE_DIR}/gear_shifting_dbg.h)

if(CODEGEN_PATH)
  find_package(Java REQUIRED COMPONENTS Runtime)
  add_custom_command(
    OUTPUT ${GENERATED}
    COMMAND ${Java_JAVA_EXECUTABLE} -Djava.security.manager=allow -cp "${CODEGEN_PATH}/*"
            codegen.Main -p ssc -l cx -o gear_shifting gear_shifting.xml
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/gear_shifting.xml ${CMAKE_CURRENT_SOURCE_DIR}/codegen.cfg
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating the state machine from gear_shifting.xml"
    VERBATIM)
endif()

add_executable(gear_shifting
  main.c
  ${CMAKE_CURRENT_SOURCE_DIR}/gear_shifting.c
  ${TIMER_SERVICE}/timer_service.c)
target_include_directories(gear_shifting PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${TIMER_SERVICE})

if(MSVC)
  target_compile_options(gear_shifting PRIVATE /W4)
else()
  target_compile_options(gear_shifting PRIVATE -Wall -Wextra)
endif()
