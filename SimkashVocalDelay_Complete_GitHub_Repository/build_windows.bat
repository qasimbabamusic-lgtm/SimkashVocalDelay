@echo off
setlocal
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 %*
if errorlevel 1 exit /b %errorlevel%
cmake --build build --config Release --target SimkashVocalDelay_VST3
if errorlevel 1 exit /b %errorlevel%
echo.
echo Build finished. Check build\SimkashVocalDelay_artefacts\Release\VST3\
endlocal
