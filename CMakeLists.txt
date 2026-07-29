cmake_minimum_required (VERSION 3.31.5)
project(KdTreeSimple VERSION 1.0 LANGUAGES CXX)

# Глобальные настройки
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(MSVC)
	add_compile_options(/utf-8)
	add_compile_options(/std:c++latest)
endif()


# Project
add_executable (${PROJECT_NAME} )
block()
	target_sources(${PROJECT_NAME} PRIVATE "main.cpp" "KdTreeSimple.h")
endblock()



















