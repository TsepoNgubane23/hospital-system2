# Banking System (C++17 + MySQL)

A secure console-based banking system built with C++17, MySQL, and Windows CNG for SHA-256 hashing. Optional stubs for networking are provided.

## Features
- Core: create account, login, deposit, withdraw, transfer, export CSV
- Security: SHA-256 via Windows BCrypt (no third-party), masked password input
- Persistence: MySQL database using Connector/C++ (legacy API)
- Admin: list all users and balances
- Tests: minimal unit tests for hashing and validation

## Project Layout
- `include/` headers (`Bank.h`, `Account.h`, `Transaction.h`, `Database.h`, `MySQLDatabase.h`, `Security.h`)
- `src/` implementations and `main.cpp`
- `tests/` minimal Catch-like harness and tests
- `sql/schema.sql` database schema

## Prerequisites (Windows)
1. MySQL Server (8.x recommended)
2. MySQL Connector/C++ (8.x). Install and note:
   - Include dir containing `cppconn/*.h`
   - Library file e.g. `mysqlcppconn.lib`
3. CMake 3.16+
4. MSVC (Visual Studio) or MinGW with compatible libs

## Configure MySQL paths
Set environment variables or pass CMake cache entries:
- `MYSQLCPPCONN_INCLUDE_DIR` -> path to `include` containing `cppconn/`
- `MYSQLCPPCONN_LIBRARY` -> full path to `mysqlcppconn.lib`

Example (PowerShell):
```powershell
$env:MYSQLCPPCONN_INCLUDE_DIR = "C:\\Program Files\\MySQL\\Connector C++ 8.0\\include"
$env:MYSQLCPPCONN_LIBRARY = "C:\\Program Files\\MySQL\\Connector C++ 8.0\\lib64\\vs14\\mysqlcppconn.lib"
```

## Database setup
Import the schema:
```sql
SOURCE sql/schema.sql;
```

Set runtime env vars for the app:
- `DB_HOST` (default `127.0.0.1`)
- `DB_PORT` (default `3306`)
- `DB_USER` (default `root`)
- `DB_PASS` (default empty)
- `DB_NAME` (default `bank_db`)

## Build
```powershell
cmake -S . -B build -G "Ninja"
cmake --build build --config Release
```
Run app:
```powershell
$env:DB_USER="root"; $env:DB_PASS="yourpass"
./build/src/banking_app.exe
```

Run tests:
```powershell
ctest --test-dir build
```

## Notes
- Balance view in UI can be improved by adding a direct `getBalance` method in `Bank` to call `IDatabase::getBalance`. For brevity, current demo shows balance after transactions.
- For Linux/macOS: replace SHA-256 implementation with OpenSSL (not included here). Update `Security.cpp` accordingly and link `OpenSSL::Crypto`.

## Optional Networking
Stubs can be added with `ENABLE_NETWORK=ON` and implementing a TCP server using ASIO/WinSock that forwards requests to `Bank`.
