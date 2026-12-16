@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build

set GPP=
set DEVCPP=0
where g++ >nul 2>nul
if %errorlevel%==0 (
    set GPP=g++
) else if exist "D:\Dev-Cpp\bin\mingw32-g++.exe" (
    set "PATH=D:\Dev-Cpp\bin;%PATH%"
    set "GPP=D:\Dev-Cpp\bin\mingw32-g++.exe"
    set DEVCPP=1
) else if exist "C:\msys64\mingw64\bin\g++.exe" (
    set "GPP=C:\msys64\mingw64\bin\g++.exe"
)

if "%GPP%"=="" (
    echo Errore: nessun compilatore g++ trovato nel PATH o in D:\Dev-Cpp\bin.
    exit /b 1
)

echo Compilazione La Guglia - Xbox Edition (PC + XInput Controller) con %GPP%...
if "%DEVCPP%"=="1" goto :devcpp_build

"%GPP%" -O2 -Wall -Wextra -mwindows src\main.cpp src\engine2d.cpp src\audio.cpp src\sprites.cpp src\data.cpp src\map2d.cpp src\game2d.cpp -lgdi32 -lwinmm -o build\LaGuglia_XboxEdition.exe
if errorlevel 1 goto :fail
echo Compilazione completata: xbox\build\LaGuglia_XboxEdition.exe
if "%1"=="run" start "" build\LaGuglia_XboxEdition.exe
exit /b 0

:devcpp_build
"%GPP%" -c -O2 -Wall -Wextra src\main.cpp -o build\main.o
if errorlevel 1 goto :fail
"%GPP%" -c -O2 -Wall -Wextra src\engine2d.cpp -o build\engine2d.o
if errorlevel 1 goto :fail
"%GPP%" -c -O2 -Wall -Wextra src\audio.cpp -o build\audio.o
if errorlevel 1 goto :fail
"%GPP%" -c -O2 -Wall -Wextra src\sprites.cpp -o build\sprites.o
if errorlevel 1 goto :fail
"%GPP%" -c -O2 -Wall -Wextra src\data.cpp -o build\data.o
if errorlevel 1 goto :fail
"%GPP%" -c -O2 -Wall -Wextra src\map2d.cpp -o build\map2d.o
if errorlevel 1 goto :fail
"%GPP%" -c -O2 -Wall -Wextra src\game2d.cpp -o build\game2d.o
if errorlevel 1 goto :fail

D:\Dev-Cpp\bin\ld.exe --subsystem windows -Bdynamic -o build\LaGuglia_XboxEdition.exe D:\Dev-Cpp\lib\crt2.o D:\Dev-Cpp\lib\gcc\mingw32\3.4.2\crtbegin.o -LD:\Dev-Cpp\lib\gcc\mingw32\3.4.2 -LD:\Dev-Cpp\lib\gcc -LD:\Dev-Cpp\mingw32\lib -LD:\Dev-Cpp\lib build\main.o build\engine2d.o build\audio.o build\sprites.o build\data.o build\map2d.o build\game2d.o -lstdc++ -lgdi32 -lwinmm -lmingw32 -lgcc -lmoldname -lmingwex -lmsvcrt -luser32 -lkernel32 -ladvapi32 -lshell32 -lmingw32 -lgcc -lmoldname -lmingwex -lmsvcrt D:\Dev-Cpp\lib\gcc\mingw32\3.4.2\crtend.o
if errorlevel 1 goto :fail
echo Compilazione completata: xbox\build\LaGuglia_XboxEdition.exe
if "%1"=="run" start "" build\LaGuglia_XboxEdition.exe
exit /b 0

:fail
echo Compilazione Xbox Edition fallita!
exit /b 1
