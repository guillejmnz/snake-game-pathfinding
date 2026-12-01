@echo off
setlocal
pushd "%~dp0.." || exit /b 1

where git >nul 2>&1 || (echo Git is required on PATH.& goto :failure)
where premake5 >nul 2>&1 || (echo Premake5 is required on PATH.& goto :failure)
set /p "raylibRevision=" < vendor\raylib-revision.txt || goto :failure

if not exist vendor\raylib\ (
    git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git vendor/raylib || goto :failure
)

if exist vendor\raylib\.git (
    for /f %%i in ('git -C vendor/raylib rev-parse HEAD') do set "raylibHead=%%i"
)
if /i not "%raylibHead%"=="%raylibRevision%" (
    echo Expected Raylib 5.5 at %raylibRevision% in vendor\raylib.
    goto :failure
)

premake5 vs2022 || goto :failure
popd
exit /b 0

:failure
popd
exit /b 1
