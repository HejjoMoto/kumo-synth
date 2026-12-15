@echo off
REM Builds Kumo Synth as a Windows VST3 with Visual Studio 2022, runs the tests,
REM and copies the plugin to the standard VST3 folder (asks for admin rights).
REM Requirements: Visual Studio 2022 with "Desktop development with C++", CMake, Git.

setlocal
cd /d "%~dp0"

cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || goto :fail
cmake --build build --config Release --parallel || goto :fail

echo.
echo Running tests...
build\tests\ChordEngineTests_artefacts\Release\ChordEngineTests.exe || goto :fail
build\tests\HostRenderTest_artefacts\Release\HostRenderTest.exe "build\KumoSynth_artefacts\Release\VST3\Kumo Synth.vst3" renders || goto :fail
build\tests\InProcessTest_artefacts\Release\InProcessTest.exe renders || goto :fail

echo.
echo Build OK. Plugin: build\KumoSynth_artefacts\Release\VST3\Kumo Synth.vst3
echo Copying to "C:\Program Files\Common Files\VST3" (a Windows admin prompt may appear)...
powershell -NoProfile -Command "Start-Process -Verb RunAs -Wait powershell -ArgumentList '-NoProfile','-Command','Copy-Item -Recurse -Force -LiteralPath ''%CD%\build\KumoSynth_artefacts\Release\VST3\Kumo Synth.vst3'' -Destination ''C:\Program Files\Common Files\VST3\'''"
echo Done. In FL Studio: Options ^> Manage plugins ^> Find installed plugins, then add Kumo Synth to the Channel Rack.
pause
exit /b 0

:fail
echo.
echo BUILD OR TEST FAILED - see the messages above.
pause
exit /b 1
