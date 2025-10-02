cmake_minimum_required(VERSION 3.22)
project(nose_ui)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(QT_STATIC ON)

find_package(Qt6 COMPONENTS Core Gui Widgets SerialBus Charts Svg SvgWidgets REQUIRED)

if (WIN32)
    include_directories("C:/msys64/mingw64/include/modbus")
    link_directories("C:/msys64/mingw64/lib/modbus")
    set(LIBMODBUS_LIB modbus)
elseif (UNIX)
    find_path(LIBMODBUS_INCLUDE_DIR modbus.h)
    find_library(LIBMODBUS_LIB modbus)
    include_directories(${LIBMODBUS_INCLUDE_DIR})
endif ()

include_directories(${CMAKE_SOURCE_DIR}/src)

add_subdirectory(src)