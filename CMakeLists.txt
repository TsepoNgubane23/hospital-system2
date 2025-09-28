cmake_minimum_required(VERSION 3.16)
project(BankingSystem CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_NETWORK "Build networking (client/server) stubs" OFF)

# Allow user to specify MySQL Connector/C++ include/lib paths
set(MYSQLCPPCONN_INCLUDE_DIR "$ENV{MYSQLCPPCONN_INCLUDE_DIR}" CACHE PATH "Path to MySQL Connector/C++ include directory")
set(MYSQLCPPCONN_LIBRARY "$ENV{MYSQLCPPCONN_LIBRARY}" CACHE FILEPATH "Path to mysqlcppconn library (e.g., libmysqlcppconn.lib)")

# Windows bcrypt for SHA-256
if (WIN32)
  set(BCrypt_LIB bcrypt)
endif()

# Targets
include(CTest)
enable_testing()
add_subdirectory(src)
add_subdirectory(tests)

# Convenience install target
install(DIRECTORY include/ DESTINATION include)
