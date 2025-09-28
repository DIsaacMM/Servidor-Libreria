cmake_minimum_required(VERSION 3.10)
project(BookstoreServerClient C)

set(CMAKE_C_STANDARD 11)

# Servidor
add_executable(server server.c)
target_link_libraries(server pthread)

# Cliente
add_executable(client client.c)

# Opcional: dejar ejecutables en la raíz del proyecto
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${ CMAKE_SOURCE_DIR })
