@echo off
rem Builds and runs NIGHT LASH on Windows using MSYS2 UCRT64 (g++ + SFML 2.6).
cd /d "%~dp0"
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
g++ -O2 -c vice_project_doom.cpp -o vice_project_doom.o || goto :fail
g++ vice_project_doom.o -o vice-project-doom.exe -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system || goto :fail
del vice_project_doom.o
vice-project-doom.exe
goto :eof
:fail
echo Build failed. Install MSYS2 and run:  pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sfml
pause
