cmake_minimum_required(VERSION 3.15)
project(http_from_scratch LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)
add_compile_options(-Wall -Wextra -Werror)

find_package(PkgConfig REQUIRED)
pkg_check_modules(uring REQUIRED IMPORTED_TARGET liburing)

add_executable(sequential "src/sequential.c")
add_executable(forking "src/forking.c")
add_executable(preforking "src/preforking.c")
add_executable(threaded "src/threaded.c")
add_executable(prethreaded "src/prethreaded.c")
add_executable(poll "src/poll.c")
add_executable(epoll "src/epoll.c")
add_executable(epoll_et "src/epoll_et.c")
add_executable(io_uring "src/io_uring.c")
target_link_libraries(io_uring PRIVATE PkgConfig::uring)