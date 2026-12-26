@echo off
REM This file is part of DoomsDay 2026.
REM Licensed under the GNU General Public License v3.0 or later (GPL-3.0-or-later).
REM See LICENSE or <https://www.gnu.org/licenses/> for details.
setlocal enabledelayedexpansion

REM DoomsDay 2000 (DOOM v1.0c) - Self-Contained Windows NMAKE Build Script
REM Usage:
REM   build_nmake.bat [x64|x86|arm64] [all|clean]

set "ARCH=%~1"
if "%ARCH%"=="" set "ARCH=x64"

set "TARGET=%~2"
if "%TARGET%"=="" set "TARGET=all"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSINSTALL="

if exist "%VSWHERE%" (
    for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
        set "VSINSTALL=%%i"
    )
)

if "%VSINSTALL%"=="" (
    if exist "C:\Program Files\Microsoft Visual Studio\18\Community" (
        set "VSINSTALL=C:\Program Files\Microsoft Visual Studio\18\Community"
    ) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Enterprise" (
        set "VSINSTALL=C:\Program Files\Microsoft Visual Studio\2022\Enterprise"
    ) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community" (
        set "VSINSTALL=C:\Program Files\Microsoft Visual Studio\2022\Community"
    )
)

if "%VSINSTALL%"=="" (
    echo ERROR: Visual Studio installation not found.
    exit /b 1
)

set "VCVARS=%VSINSTALL%\VC\Auxiliary\Build\vcvarsall.bat"
if not exist "%VCVARS%" (
    echo ERROR: vcvarsall.bat not found at "%VCVARS%".
    exit /b 1
)

set "VCARCH=%ARCH%"
if /I "%ARCH%"=="arm64" (
    if /I not "%PROCESSOR_ARCHITECTURE%"=="ARM64" set "VCARCH=amd64_arm64"
)
if /I "%ARCH%"=="x86" (
    if /I "%PROCESSOR_ARCHITECTURE%"=="AMD64" set "VCARCH=amd64_x86"
)

call "%VCVARS%" %VCARCH%
if errorlevel 1 exit /b 1

if "%ARCH%"=="x86" (
    set "TRIPLET=x86-windows"
) else if "%ARCH%"=="arm64" (
    set "TRIPLET=arm64-windows"
) else (
    set "TRIPLET=x64-windows"
)

if "%PDCURSES_DIR%"=="" (
    if exist "C:\vcpkg\installed\%TRIPLET%\include\curses.h" (
        set "PDCURSES_DIR=C:\vcpkg\installed\%TRIPLET%"
    ) else if exist "%VCPKG_INSTALLATION_ROOT%\installed\%TRIPLET%\include\curses.h" (
        set "PDCURSES_DIR=%VCPKG_INSTALLATION_ROOT%\installed\%TRIPLET%"
    ) else if exist "%VCPKG_ROOT%\installed\%TRIPLET%\include\curses.h" (
        set "PDCURSES_DIR=%VCPKG_ROOT%\installed\%TRIPLET%"
    )
)

set "TMPMAK=%TEMP%\doomsday_nmake_%RANDOM%.mak"
>  "%TMPMAK%" echo CC      = cl
>> "%TMPMAK%" echo LD      = link
>> "%TMPMAK%" echo TARGET  = dd26.exe
>> "%TMPMAK%" echo OBJDIR  = build\%ARCH%
>> "%TMPMAK%" echo CFLAGS  = /nologo /TC /Za /W4 /WX /sdl /O2 /D_CRT_SECURE_NO_WARNINGS /Isrc /I"%PDCURSES_DIR%\include"
>> "%TMPMAK%" echo LDFLAGS = /nologo /LIBPATH:"%PDCURSES_DIR%\lib"
>> "%TMPMAK%" echo LIBS    = pdcurses.lib
>> "%TMPMAK%" echo OBJS    = $(OBJDIR)\main.obj $(OBJDIR)\data.obj $(OBJDIR)\help_data.obj $(OBJDIR)\plans.obj $(OBJDIR)\math_util.obj $(OBJDIR)\curses_ui.obj $(OBJDIR)\help.obj $(OBJDIR)\score.obj $(OBJDIR)\move.obj $(OBJDIR)\maze.obj $(OBJDIR)\bem.obj $(OBJDIR)\things.obj $(OBJDIR)\actions.obj $(OBJDIR)\places.obj $(OBJDIR)\misc.obj $(OBJDIR)\check.obj
>> "%TMPMAK%" echo all: $(OBJDIR) $(TARGET)
>> "%TMPMAK%" echo $(OBJDIR):
>> "%TMPMAK%" echo 	@if not exist "$(OBJDIR)" mkdir "$(OBJDIR)"
>> "%TMPMAK%" echo {src}.c{$(OBJDIR)}.obj::
>> "%TMPMAK%" echo 	$(CC) $(CFLAGS) /c /Fo"$(OBJDIR)\\" $^<
>> "%TMPMAK%" echo $(TARGET): $(OBJS)
>> "%TMPMAK%" echo 	$(LD) $(LDFLAGS) /OUT:$(TARGET) $(OBJS) $(LIBS)
>> "%TMPMAK%" echo clean:
>> "%TMPMAK%" echo 	@if exist "$(TARGET)" del /Q "$(TARGET)"
>> "%TMPMAK%" echo 	@if exist "build" rmdir /S /Q "build"

nmake /NOLOGO /F "%TMPMAK%" %TARGET%
set "RC=%errorlevel%"
if exist "%TMPMAK%" del /Q "%TMPMAK%"
exit /b %RC%
