cmake_minimum_required(VERSION 3.20)
project(pdftext VERSION 1.0.0 LANGUAGES CXX)

find_package(unofficial-poppler CONFIG REQUIRED)

# Match the static CRT used by the x64-windows-static vcpkg triplet so the
# result is a single self-contained executable.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_executable(pdftext main.cpp)
target_compile_features(pdftext PRIVATE cxx_std_17)
target_link_libraries(pdftext PRIVATE unofficial::poppler::poppler-cpp)

if(MSVC)
    target_compile_options(pdftext PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(pdftext PRIVATE -Wall -Wextra)
endif()

install(TARGETS pdftext RUNTIME DESTINATION .)
