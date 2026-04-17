@echo off

echo ==============================
echo EXPORT LIBRARY

echo ==============================

if exist dist rmdir /s /q dist

mkdir dist


echo COMPILING OBJECTS

g++ -c src\*.cpp dependencies\glad\src\glad.c ^
-I include ^
-I dependencies ^
-I dependencies\glad\include ^
-I dependencies\glfw-3.4\include


echo CREATING STATIC LIBRARY

ar rcs dist\libMatrixEngine.a *.o


echo BUILDING SINGLE HEADER

python tools\pack_single_header.py


del *.o


echo ==============================
echo LIBRARY READY

echo ==============================

pause
