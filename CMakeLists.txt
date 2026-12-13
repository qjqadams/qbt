cmake_minimum_required(VERSION 3.16)

project(QJQ LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(PLATFORM "windows" CACHE STRING "Target platform: termux, linux or windows")
set_property(CACHE PLATFORM PROPERTY STRINGS termux linux windows)

file(GLOB_RECURSE HOST_CORE_SOURCES CONFIGURE_DEPENDS
    "host/src/*.c"
    "host/common/src/*.c"
    "host/common/tinycrypt/src/*.c"
)

set(HOST_LAYER_SOURCES
    "host/att/src/att.c"
    "host/att/src/att_db.c"
    "host/att/src/att_internal.c"
    "host/gap/src/gap.c"
    "host/gap/src/gap_internal.c"
    "host/gatt/src/gatt.c"
    "host/gatt/src/gatt_internal.c"
    "host/hci/src/hci.c"
    "host/hci/src/hci_transport_h4.c"
    "host/hci/src/btsnoop.c"
    "host/hci/src/hci_internal.c"
    "host/l2cap/src/l2cap.c"
    "host/l2cap/src/l2cap_internal.c"
    "host/sm/src/sm.c"
    "host/sm/src/sm_internal.c"
)

set(HOST_TEST_SOURCES
    "host/test/src/hci_test.c"
    "host/test/src/l2cap_test.c"
    "host/test/src/att_test.c"
    "host/test/src/gap_test.c"
    "host/test/src/gatt_test.c"
    "host/test/src/sm_test.c"
)

set(PLATFORM_SOURCES "platform/src/main.c")

if(PLATFORM STREQUAL "termux")
    list(APPEND PLATFORM_SOURCES "platform/src/termux.c")
elseif(PLATFORM STREQUAL "linux")
    list(APPEND PLATFORM_SOURCES "platform/src/linux.c")
elseif(PLATFORM STREQUAL "windows")
    list(APPEND PLATFORM_SOURCES "platform/src/windows.c")
else()
    message(FATAL_ERROR "Unsupported PLATFORM '${PLATFORM}'. Use termux, linux or windows.")
endif()

add_executable(QJQ
    ${HOST_CORE_SOURCES}
    ${HOST_LAYER_SOURCES}
    ${HOST_TEST_SOURCES}
    ${PLATFORM_SOURCES}
)

set_target_properties(QJQ PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)

include_directories(
    "${CMAKE_SOURCE_DIR}/host/include"
    "${CMAKE_SOURCE_DIR}/host/common/include"
    "${CMAKE_SOURCE_DIR}/host/common/tinycrypt/include"
    "${CMAKE_SOURCE_DIR}/host/common/micro-ecc/include"
    "${CMAKE_SOURCE_DIR}/host/common/rijndael/include"
    "${CMAKE_SOURCE_DIR}/host/att/include"
    "${CMAKE_SOURCE_DIR}/host/gap/include"
    "${CMAKE_SOURCE_DIR}/host/gatt/include"
    "${CMAKE_SOURCE_DIR}/host/hci/include"
    "${CMAKE_SOURCE_DIR}/host/l2cap/include"
    "${CMAKE_SOURCE_DIR}/host/sm/include"
    "${CMAKE_SOURCE_DIR}/platform/include"
)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(QJQ PRIVATE
        -Wall
        -O0
        -g
        -Werror
        -fno-common
        -ffunction-sections
        -fdata-sections
        -Wno-gnu-variable-sized-type-not-at-end
    )
endif()

find_package(Threads REQUIRED)
target_link_libraries(QJQ PRIVATE Threads::Threads)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBUSB REQUIRED IMPORTED_TARGET libusb-1.0)
target_link_libraries(QJQ PRIVATE PkgConfig::LIBUSB)

if(MINGW OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_options(QJQ PRIVATE -Wl,-Map=${CMAKE_SOURCE_DIR}/bin/QJQ.map)
endif()
