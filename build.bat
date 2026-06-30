@echo off
echo =============================================
echo   Building Banking Management System
echo =============================================

g++ -std=c++17 -Wall -Wextra -O2 ^
    main.cpp ^
    Utils.cpp ^
    Account.cpp ^
    Transaction.cpp ^
    SavingsAccount.cpp ^
    CurrentAccount.cpp ^
    DataManager.cpp ^
    Bank.cpp ^
    -o BankingSystem.exe

IF %ERRORLEVEL% EQU 0 (
    echo.
    echo [SUCCESS] Build complete! Run BankingSystem.exe to start.
    echo.
) ELSE (
    echo.
    echo [FAILED]  Build failed. See errors above.
    echo.
)
pause
