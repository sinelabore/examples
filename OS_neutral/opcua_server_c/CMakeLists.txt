# An OPC UA server. See README.md.
#
#   cmake -S . -B build
#   cmake --build build
#   ./build/opcua_server           (Windows: build\Debug\opcua_server.exe)
#
# The generated code in the folder generated is part of the example, so it builds
# without the code generator. After a change to the model, name the folder of
# codegen.jar and generate it again:
#
#   cmake -S . -B build -DCODEGEN_PATH=/path/to/sinelabore
#   cmake --build build --target generate
#
# or set the environment variable CODEGEN_PATH.
cmake_minimum_required(VERSION 3.16)

# before project(), which would choose Debug with the Microsoft compiler
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Release, RelWithDebInfo or Debug")
endif()
project(opcua_server C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CODEGEN_PATH AND DEFINED ENV{CODEGEN_PATH})
  set(CODEGEN_PATH "$ENV{CODEGEN_PATH}")
endif()

if(MSVC)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)      # fopen()
endif()

# ------------------------------------------------------------ Mbed TLS, the part needed

set(MBEDTLS ${CMAKE_CURRENT_SOURCE_DIR}/lib/mbedtls)
set(CRYPTO ${MBEDTLS}/tf-psa-crypto)
file(GLOB MBEDTLS_SOURCES CONFIGURE_DEPENDS
  ${MBEDTLS}/library/*.c ${CRYPTO}/core/*.c ${CRYPTO}/extras/*.c ${CRYPTO}/platform/*.c
  ${CRYPTO}/utilities/*.c ${CRYPTO}/drivers/builtin/src/*.c)
add_library(mbedtls STATIC ${MBEDTLS_SOURCES})
target_include_directories(mbedtls
  PUBLIC ${MBEDTLS} ${MBEDTLS}/include ${CRYPTO}/include ${CRYPTO}/drivers/builtin/include
  PRIVATE ${MBEDTLS}/library ${CRYPTO}/core ${CRYPTO}/dispatch ${CRYPTO}/extras ${CRYPTO}/platform
          ${CRYPTO}/utilities ${CRYPTO}/drivers/builtin/src)
target_compile_definitions(mbedtls PUBLIC
  MBEDTLS_CONFIG_FILE="server_x509_config.h" TF_PSA_CRYPTO_CONFIG_FILE="server_crypto_config.h")
if(WIN32)
  target_link_libraries(mbedtls PUBLIC bcrypt)
endif()

# ------------------------------------------------------------ the server

if(WIN32)
  set(PLATFORM src/platform/platform_windows.c)
else()
  set(PLATFORM src/platform/platform_posix.c)
endif()

# all but main.c and the files of the device
set(MACHINE
  generated/opcua.c generated/opcua_trace.c generated/session.c generated/session_trace.c
  generated/subscription.c generated/subscription_trace.c generated/standard_nodes.c
  src/server/coding.c src/server/sessions.c src/server/subscriptions.c src/server/publishing.c
  src/server/monitoring.c src/server/nodes.c src/server/attributes.c src/server/writing.c
  src/server/server.c src/security/certificate.c src/security/security.c src/security/trust.c
  src/security/identity.c src/security/crypto.c lib/timer_service/timer_service.c ${PLATFORM})

# Flags, folders and libraries that every program here needs.
function(server_program name)
  target_include_directories(${name} PRIVATE
    src/device src/platform src/security src/server generated lib/timer_service)
  target_link_libraries(${name} PRIVATE mbedtls)
  if(WIN32)
    target_link_libraries(${name} PRIVATE ws2_32 bcrypt advapi32)
  endif()
  # a variable of the wrong type in device.c has to be an error; C4057: a wrong sign, C4048: the arrays of SET_STRING
  if(MSVC)
    target_compile_options(${name} PRIVATE /W3 /we4133 /wd4048 /w34057 /Zc:preprocessor)
  else()
    target_compile_options(${name} PRIVATE -Wall -Wextra -Werror=incompatible-pointer-types)
  endif()
endfunction()

add_executable(opcua_server
  src/server/main.c src/security/password.c
  src/device/device.c src/device/userhandling.c src/device/clienthandling.c src/device/securitylog.c
  ${MACHINE})
server_program(opcua_server)

# ------------------------------------------------------------ generate: the code of the machines, then the pictures

if(CODEGEN_PATH)
  find_package(Java REQUIRED COMPONENTS Runtime)
  set(MODEL ${CMAKE_CURRENT_SOURCE_DIR}/model)
  set(CODEGEN ${Java_JAVA_EXECUTABLE} -cp "${CODEGEN_PATH}/*" codegen.Main)

  # what: a name for this step; the arguments after it: those of the generator
  function(generator_step what)
    cmake_parse_arguments(STEP "" "" "RUN;AFTER" ${ARGN})
    add_custom_command(OUTPUT ${what} COMMAND ${CODEGEN} ${STEP_RUN} DEPENDS ${STEP_AFTER}
      WORKING_DIRECTORY ${MODEL} COMMENT "Generating ${what}" VERBATIM)
    set_source_files_properties(${what} PROPERTIES SYMBOLIC TRUE)
  endfunction()

  # one model file with three classes: a run writes the files of all of them
  generator_step(machines-code RUN -Trace -p ssc -l cx -o ../generated/ opcua_server.xml)
  generator_step(machines-pictures AFTER machines-code RUN -p ssc -l svg -o ../generated/ opcua_server.xml)
  set(PICTURES machines-pictures)
  # an activity is found by its name, in whichever class it is
  foreach(activity
    nextMessage checkHello checkOpen unlockOpen checkMessage checkToken checkSequence grantToken
    handleService getEndpoints createSession activateSession closeSession otherService askSession
    browse checkQuery putReferences browseNext takePoint releasePoints readValues readNode
    writeValues writeNode findServers registerNodes unregisterNodes translatePaths translatePath takeStep
    createSubscription modifySubscription setPublishingMode publish republish deleteSubscriptions
    createItems createItem modifyItems modifyItem setMonitoringMode deleteItems
    servePublish
    startCycle sampleItems sendValues)
    generator_step(${activity}-picture AFTER machines-code
      RUN -p ssc -l svg -t ${activity} -o ../generated/${activity} opcua_server.xml)
    list(APPEND PICTURES ${activity}-picture)
  endforeach()
  add_custom_target(generate
    COMMAND ${CMAKE_COMMAND} -E rm -f opcua_trace.java session_trace.java subscription_trace.java
    DEPENDS ${PICTURES}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/generated VERBATIM)
endif()
