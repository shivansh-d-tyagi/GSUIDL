@echo off

echo ==============================
echo DEVELOPMENT BUILD

echo ==============================

g++ -c src\*.cpp dependencies\glad\src\glad.c ^
-I include ^
-I dependencies ^
-I dependencies\glad\include ^
-I dependencies\glfw-3.4\include

g++ examples\main.cpp *.o ^
-I include ^
-I dependencies ^
-I dependencies\glad\include ^
-I dependencies\glfw-3.4\include ^
-L dependencies\lib ^
-lglfw3 ^
-lopengl32 ^
-lgdi32 ^
-o dev_test.exe

if %errorlevel% neq 0 (
    echo BUILD FAILED
    pause
    exit /b
)

echo RUNNING TEST

dev_test.exe

pause
