cmake_minimum_required(VERSION 3.14)
project(LifePilot VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include third_party httplib (header-only)
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/third_party")

# Include libsodium (MinGW prebuilt)
set(LIBSODIUM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libsodium")
set(LIBSODIUM_ROOT "${LIBSODIUM_DIR}/libsodium-win64")

# Add executable
add_executable(LifePilot
  src/main.cpp
)

# MinGW specific settings
if(MINGW)
    target_compile_definitions(LifePilot PRIVATE _WIN32_WINNT=0x0A00)
    target_link_libraries(LifePilot PRIVATE ws2_32)
endif()

# Link libsodium (static library)
target_include_directories(LifePilot PRIVATE
  "${LIBSODIUM_DIR}/libsodium-win64/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
target_link_libraries(LifePilot PRIVATE
  "${LIBSODIUM_DIR}/libsodium-win64/lib/libsodium.dll.a"
  ws2_32
)

# nlohmann json (header-only, local copy)
target_include_directories(LifePilot PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/nlohmann"
)

# MySQL C API (Connector/C++ not required - use mysql C API)
set(MYSQL_DIR "C:/Program Files/MySQL/MySQL Server 8.0")
target_include_directories(LifePilot PRIVATE "${MYSQL_DIR}/include")
target_link_libraries(LifePilot PRIVATE "${MYSQL_DIR}/lib/libmysql.lib")