cmake_minimum_required(VERSION 3.16)

project(LibraryManagementSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    Crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG v1.2.0
)
FetchContent_MakeAvailable(Crow)

FetchContent_Declare(
    libpqxx
    GIT_REPOSITORY https://github.com/jtv/libpqxx.git
    GIT_TAG 7.10.1
)
FetchContent_MakeAvailable(libpqxx)

add_executable(
    library_api
    src/main.cpp
    src/repositories/library_repository.cpp
    src/routes/api_routes.cpp
)

target_include_directories(library_api PRIVATE include)
target_link_libraries(library_api PRIVATE Crow::Crow pqxx)
target_compile_definitions(
    library_api
    PRIVATE LIBRARY_FRONTEND_DIR="${CMAKE_CURRENT_SOURCE_DIR}/frontend"
)
