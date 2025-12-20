cmake_minimum_required(VERSION 3.21)

include(GNUInstallDirs)

project(myyuv_py)

set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(yuv-manipulations-2)

set(PYBIND11_FINDPYTHON ON)
find_package(pybind11 CONFIG REQUIRED)

pybind11_add_module(${PROJECT_NAME} pybind.cpp)

set_target_properties(${PROJECT_NAME} PROPERTIES INSTALL_RPATH "$ORIGIN")

target_link_libraries(${PROJECT_NAME} PUBLIC myyuv_lib)

install(TARGETS ${PROJECT_NAME} COMPONENT python LIBRARY DESTINATION "${PYTHON_LIBRARY_DIR}")
install(IMPORTED_RUNTIME_ARTIFACTS myyuv_lib LIBRARY DESTINATION "${PYTHON_LIBRARY_DIR}")
