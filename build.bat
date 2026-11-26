@echo off
rem LabelPrinter build script.
rem   build.bat [build]   Release-Build nach build\LabelPrinter.exe
rem   build.bat clean     build\ loeschen
rem   build.bat rebuild   clean + build
rem   build.bat run       bei Bedarf bauen, dann starten
rem   build.bat debug     Debug-Build nach build\debug\LabelPrinter.exe
rem   build.bat package   Release-Build + Selbsttest, dann release\LabelPrinter-<Version>-win64.zip
rem
rem Compiler: MSVC (vswhere + vcvars64.bat) wird bevorzugt. Ist kein MSVC installiert,
rem wird MSYS2 UCRT64 g++ (C:\msys64\ucrt64\bin, sonst ein g++ im PATH) mit statischer Laufzeit verwendet.
rem Mit "set LABELPRINTER_COMPILER=msvc" bzw. "=gcc" laesst sich die Wahl erzwingen.

setlocal EnableExtensions EnableDelayedExpansion
pushd "%~dp0" || (echo FEHLER: Projektverzeichnis nicht erreichbar. & exit /b 1)

set "ACTION=%~1"
if "%ACTION%"=="" set "ACTION=build"
set "RC=0"

if /i "%ACTION%"=="build"   goto :cmd_build
if /i "%ACTION%"=="clean"   goto :cmd_clean
if /i "%ACTION%"=="rebuild" goto :cmd_rebuild
if /i "%ACTION%"=="run"     goto :cmd_run
if /i "%ACTION%"=="debug"   goto :cmd_debug
if /i "%ACTION%"=="package" goto :cmd_package
echo Unbekannter Befehl "%ACTION%".
echo Verwendung: build.bat [build^|clean^|rebuild^|run^|debug^|package]
set "RC=2"
goto :end

:cmd_build
call :build release
set "RC=%ERRORLEVEL%"
goto :end

:cmd_debug
call :build debug
set "RC=%ERRORLEVEL%"
goto :end

:cmd_clean
call :clean
set "RC=%ERRORLEVEL%"
goto :end

:cmd_package
rem No clean here: build\ may hold the user's LabelPrinter.ini. Project sources are always recompiled.
call :build release
if errorlevel 1 (set "RC=1" & goto :end)
rem Redirected output: the GUI exe writes to the file, and cmd waits for its exit code.
"build\LabelPrinter.exe" --selftest > build\selftest.log
set "TESTRC=%ERRORLEVEL%"
type build\selftest.log
if not "%TESTRC%"=="0" (
    echo FEHLER: Selbsttest fehlgeschlagen.
    set "RC=1"
    goto :end
)
powershell -NoProfile -ExecutionPolicy Bypass -File tools\package.ps1 -Exe build\LabelPrinter.exe
set "RC=%ERRORLEVEL%"
goto :end

:cmd_rebuild
call :clean
if errorlevel 1 (set "RC=1" & goto :end)
call :build release
set "RC=%ERRORLEVEL%"
goto :end

:cmd_run
call :is_up_to_date
if errorlevel 1 (
    call :build release
    if errorlevel 1 (set "RC=1" & goto :end)
) else (
    echo build\LabelPrinter.exe ist aktuell.
)
start "" "build\LabelPrinter.exe"
goto :end

:end
popd
exit /b %RC%

rem ------------------------------------------------------------------------------------------
:clean
if exist build rmdir /s /q build
if exist build (
    echo FEHLER: build\ konnte nicht geloescht werden ^(laeuft LabelPrinter.exe noch?^).
    exit /b 1
)
echo build\ geloescht.
exit /b 0

rem ------------------------------------------------------------------------------------------
:is_up_to_date
rem Exit 0 wenn build\LabelPrinter.exe neuer als alle Quellen ist, sonst 1.
powershell -NoProfile -ExecutionPolicy Bypass -Command "$e='build\LabelPrinter.exe'; if (-not (Test-Path $e)) { exit 1 }; $t=(Get-Item $e).LastWriteTimeUtc; $n=@(Get-ChildItem src,third_party -Recurse -File | Where-Object { $_.LastWriteTimeUtc -gt $t }); if ($n.Count -gt 0 -or (Get-Item 'build.bat').LastWriteTimeUtc -gt $t) { exit 1 }; exit 0"
exit /b %ERRORLEVEL%

rem ------------------------------------------------------------------------------------------
:build
set "CFG=%~1"
if /i "%LABELPRINTER_COMPILER%"=="gcc" goto :build_try_gxx
call :find_msvc
if not errorlevel 1 goto :build_msvc
if /i "%LABELPRINTER_COMPILER%"=="msvc" (
    echo FEHLER: MSVC wurde nicht gefunden ^(vswhere / vcvars64.bat^).
    echo Bitte Visual Studio oder die Build Tools mit "Desktopentwicklung mit C++" installieren.
    exit /b 1
)
:build_try_gxx
call :find_gxx
if not errorlevel 1 goto :build_gxx
echo FEHLER: Kein C++-Compiler gefunden.
echo Bitte Visual Studio / Build Tools mit "Desktopentwicklung mit C++" installieren
echo ^(oder alternativ MSYS2 mit mingw-w64-ucrt-x86_64-gcc^).
exit /b 1

rem ------------------------------------------------------------------------------------------
:find_msvc
where cl.exe >nul 2>nul && exit /b 0
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 1
set "VSINSTALL="
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%i"
if not defined VSINSTALL exit /b 1
if not exist "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" exit /b 1
call "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" >nul
where cl.exe >nul 2>nul || exit /b 1
exit /b 0

rem ------------------------------------------------------------------------------------------
:build_msvc
if /i "%CFG%"=="debug" (
    set "OUT=build\debug"
    set "CFLAGS=/Zi /MTd /Od /D_DEBUG"
    set "LFLAGS=/DEBUG"
) else (
    set "OUT=build"
    set "CFLAGS=/O2 /MT /DNDEBUG"
    set "LFLAGS="
)
if not exist "%OUT%\obj" mkdir "%OUT%\obj"
echo Kompiliere mit MSVC ^(%CFG%^) ...
rem app.rc embeds icon and manifest, so the linker must not add a second manifest.
rc /nologo /I src /fo "%OUT%\obj\app.res" src\app.rc
if errorlevel 1 (
    echo FEHLER: Ressourcen ^(app.rc^) konnten nicht kompiliert werden.
    exit /b 1
)
cl /nologo %CFLAGS% /EHsc /std:c++17 /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX /W4 ^
   /external:I third_party\imgui /external:I third_party\imgui\backends /external:W0 ^
   /I third_party\imgui /I third_party\imgui\backends ^
   /Fo"%OUT%\obj\\" /Fd"%OUT%\obj\\" /Fe"%OUT%\LabelPrinter.exe" ^
   src\*.cpp third_party\imgui\imgui*.cpp ^
   third_party\imgui\backends\imgui_impl_win32.cpp third_party\imgui\backends\imgui_impl_dx11.cpp ^
   "%OUT%\obj\app.res" ^
   /link /SUBSYSTEM:WINDOWS %LFLAGS% /MANIFEST:NO ^
   d3d11.lib dxgi.lib d3dcompiler.lib user32.lib gdi32.lib comdlg32.lib winspool.lib ^
   dwmapi.lib advapi32.lib shell32.lib imm32.lib ole32.lib
if errorlevel 1 (
    echo FEHLER: Kompilierung fehlgeschlagen.
    exit /b 1
)
echo OK: %OUT%\LabelPrinter.exe
exit /b 0

rem ------------------------------------------------------------------------------------------
:find_gxx
rem MSYS2 UCRT64 first, so another MinGW g++ earlier in PATH (e.g. mingw64) is not picked by accident.
set "GXX="
set "GXXDIR="
if exist "C:\msys64\ucrt64\bin\g++.exe" (
    set "GXX=C:\msys64\ucrt64\bin\g++.exe"
    set "GXXDIR=C:\msys64\ucrt64\bin"
)
if not defined GXX for /f "delims=" %%i in ('where g++.exe 2^>nul') do if not defined GXX (
    set "GXX=%%i"
    set "GXXDIR=%%~dpi"
)
if not defined GXX exit /b 1
exit /b 0

rem ------------------------------------------------------------------------------------------
:build_gxx
set "PATH=%GXXDIR%;%PATH%"
if /i "%CFG%"=="debug" (
    set "OUT=build\debug"
    set "OPT=-O0 -g -D_DEBUG"
    set "STRIP="
) else (
    set "OUT=build"
    set "OPT=-O2 -DNDEBUG"
    set "STRIP=-s"
)
set "COMMON=-std=c++17 -DUNICODE -D_UNICODE -DNOMINMAX -finput-charset=UTF-8 -fexec-charset=UTF-8"
set "INC=-isystem third_party/imgui -isystem third_party/imgui/backends"
set "WARN=-Wall -Wextra -Wconversion -Wshadow"
set "LIBS=-ld3d11 -ldxgi -ld3dcompiler -luser32 -lgdi32 -lcomdlg32 -lwinspool -ldwmapi -ladvapi32 -lshell32 -limm32 -lole32"
if not exist "%OUT%\obj" mkdir "%OUT%\obj"
echo Kompiliere mit g++ ^(%CFG%^): "%GXX%"

rem Cached ImGui objects are only valid for the g++ that built them (mingw64 and ucrt64 must not be mixed).
set "STAMP=%OUT%\obj\gxx.txt"
set "OLDGXX="
if exist "%STAMP%" set /p OLDGXX=<"%STAMP%"
if /i not "!OLDGXX!"=="!GXX!" (
    del /q "%OUT%\obj\*.o" 2>nul
    >"%STAMP%" echo(!GXX!
)

rem Vendored ImGui: einmalig ohne Projekt-Warnungen in build\obj kompilieren.
set "IMGUI_OBJS="
for %%f in (third_party\imgui\imgui*.cpp third_party\imgui\backends\imgui_impl_win32.cpp third_party\imgui\backends\imgui_impl_dx11.cpp) do (
    if not exist "%OUT%\obj\%%~nf.o" (
        echo   %%~nxf
        "%GXX%" %COMMON% %OPT% %INC% -c "%%f" -o "%OUT%\obj\%%~nf.o"
        if errorlevel 1 (
            echo FEHLER: Kompilierung von %%~nxf fehlgeschlagen.
            exit /b 1
        )
    )
    set "IMGUI_OBJS=!IMGUI_OBJS! "%OUT%\obj\%%~nf.o""
)

windres -I src -O coff -i src\app.rc -o "%OUT%\obj\app.res.o"
if errorlevel 1 (
    echo FEHLER: Ressourcen ^(app.rc^) konnten nicht kompiliert werden.
    exit /b 1
)

set "SRCS="
for %%f in (src\*.cpp) do set "SRCS=!SRCS! "%%f""
echo   Projektquellen
"%GXX%" %COMMON% %OPT% %WARN% %INC% %SRCS% %IMGUI_OBJS% "%OUT%\obj\app.res.o" ^
    -o "%OUT%\LabelPrinter.exe" -municode -mwindows -static -static-libgcc -static-libstdc++ %STRIP% %LIBS%
if errorlevel 1 (
    echo FEHLER: Kompilierung fehlgeschlagen.
    exit /b 1
)
echo OK: %OUT%\LabelPrinter.exe
exit /b 0
