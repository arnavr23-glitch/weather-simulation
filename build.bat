@echo off
echo Compiling OpenGL Application...

:: Compile with MinGW (if available)
if exist "C:\MinGW\bin\g++.exe" (
    echo Using MinGW...
    C:\MinGW\bin\g++.exe -o main.exe main.cpp -lopengl32 -lglu32 -lgdi32 -luser32 -lkernel32
    if %ERRORLEVEL% EQU 0 (
        echo Compilation successful! Run main.exe to start the application.
    ) else (
        echo Compilation failed!
    )
    goto :end
)

:: Compile with MSVC (if available)
if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Tools\MSVC\14.29.30133\bin\Hostx64\x64\cl.exe" (
    echo Using MSVC...
    "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Tools\MSVC\14.29.30133\bin\Hostx64\x64\cl.exe" main.cpp /Fe:main.exe opengl32.lib glu32.lib gdi32.lib user32.lib kernel32.lib
    if %ERRORLEVEL% EQU 0 (
        echo Compilation successful! Run main.exe to start the application.
    ) else (
        echo Compilation failed!
    )
    goto :end
)

:: Try to find any available compiler
where g++ >nul 2>&1
if %ERRORLEVEL% EQU 0 (
    echo Using system g++...
    g++ -o main.exe main.cpp -lopengl32 -lglu32 -lgdi32 -luser32 -lkernel32
    if %ERRORLEVEL% EQU 0 (
        echo Compilation successful! Run main.exe to start the application.
    ) else (
        echo Compilation failed!
    )
    goto :end
)

where cl >nul 2>&1
if %ERRORLEVEL% EQU 0 (
    echo Using system cl...
    cl main.cpp /Fe:main.exe opengl32.lib glu32.lib gdi32.lib user32.lib kernel32.lib
    if %ERRORLEVEL% EQU 0 (
        echo Compilation successful! Run main.exe to start the application.
    ) else (
        echo Compilation failed!
    )
    goto :end
)

echo No suitable compiler found!
echo Please install MinGW or Visual Studio to compile this application.
echo.
echo For MinGW: Download from https://www.mingw-w64.org/
echo For Visual Studio: Download Community Edition from https://visualstudio.microsoft.com/

:end
pause