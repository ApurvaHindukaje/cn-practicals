@echo off
setlocal
where g++ >nul 2>nul
if %errorlevel%==0 (
    g++ encodings.cpp -o encodings.exe -static || exit /b 1
    exit /b 0
)
where cl >nul 2>nul
if not %errorlevel%==0 (
    for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -products * -latest -property installationPath 2^>nul`) do (
        if exist "%%i\VC\Auxiliary\Build\vcvars64.bat" call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
    )
)
where cl >nul 2>nul
if %errorlevel%==0 (
    cl /nologo /EHsc /MT encodings.cpp /Fe:encodings.exe || exit /b 1
    del /q *.obj 2>nul
    exit /b 0
)
echo Error: Neither g++ nor Visual Studio cl.exe was found.
exit /b 1
