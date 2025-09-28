add_library(banking_lib
    Account.cpp
    Transaction.cpp
    MySQLDatabase.cpp
    Security.cpp
    Bank.cpp
)

# Public headers path
target_include_directories(banking_lib PUBLIC ${CMAKE_SOURCE_DIR}/include)

# MySQL Connector/C++
if (MYSQLCPPCONN_INCLUDE_DIR)
  target_include_directories(banking_lib PRIVATE ${MYSQLCPPCONN_INCLUDE_DIR})
  target_compile_definitions(banking_lib PRIVATE HAVE_MYSQL=1)
endif()
if (MYSQLCPPCONN_LIBRARY)
  target_link_libraries(banking_lib PRIVATE ${MYSQLCPPCONN_LIBRARY})
else()
  message(WARNING "MYSQLCPPCONN_LIBRARY is not set. MySQL integration will fail to link until configured.")
endif()

# Windows bcrypt for SHA-256
if (WIN32)
  target_link_libraries(banking_lib PRIVATE ${BCrypt_LIB})
endif()

add_executable(banking_app main.cpp)
target_link_libraries(banking_app PRIVATE banking_lib)
