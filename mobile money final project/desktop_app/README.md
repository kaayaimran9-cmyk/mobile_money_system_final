# Mobile Money Desktop (C++)

Native Windows desktop edition of the Mobile Money app. The C++ app uses the
same SQLite tables as the Python version, so it can read and update the existing
`mobile_money.db` file.

It supports customer and account registration, PIN login, deposits, withdrawals,
transfers, merchant payments, payment history, balance visibility, and a login
session timer.

## Build on Windows

Install Visual Studio 2022 with the **Desktop development with C++** workload,
CMake 3.20+, and vcpkg. Then install the static SQLite library:

```powershell
vcpkg install sqlite3:x64-windows-static
```

From a Visual Studio Developer PowerShell in this folder, configure and build:

```powershell
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static
cmake --build build --config Release
```

The executable searches for `mobile_money.db` beside itself and up through its
parent folders, then checks the current working directory. Keep the existing
project database in one of those locations to use its customers and transactions.
Back up the database before testing transactions.
