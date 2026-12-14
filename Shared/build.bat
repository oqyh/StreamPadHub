@echo off
setlocal EnableExtensions DisableDelayedExpansion
for %%F in ("%CD%") do set "folder=%%~nxF"
set "source=src\plugin.c"
set "manifest=plugin.json"
set "pauseBuild=1"
set "compiler=auto"
set "result=1"
set "work="
set "ERRORLEVEL="
:parse
if "%~1"=="" goto start
if /i "%~1"=="--no-pause" goto unattended
if /i "%~1"=="--msvc" goto msvc_option
if /i "%~1"=="--mingw" goto mingw_option
if /i "%~1"=="--zig" goto zig_option
echo Usage: build.bat [--no-pause] [--msvc or --mingw or --zig]
exit /b 2
:unattended
set "pauseBuild=0"
goto next
:msvc_option
set "compiler=msvc"
goto next
:mingw_option
set "compiler=mingw"
goto next
:zig_option
set "compiler=zig"
:next
shift
goto parse

:start
pushd "." || exit /b 1
echo Building %folder% for Stream Pad, Windows x64...
if not exist "..\Shared\SDK\StreamPad.h" goto incomplete
if not exist "%source%" goto incomplete
if not exist "%manifest%" goto incomplete
if not exist "obj\" mkdir "obj"
if not exist "release\" mkdir "release"
if not exist "release\" goto write_error
set "candidate=obj\build-%RANDOM%-%RANDOM%-%RANDOM%"
mkdir "%candidate%" || goto write_error
set "work=%candidate%"
set "target=release\%folder%"
set "stage=%work%\package"
mkdir "%stage%" || goto write_error
set "dll=%work%\StreamPadPlugin.dll"
set "packer=%work%\package.exe"
if not exist "..\Shared\SDK\Package.c" goto incomplete
if not exist "..\Shared\SDK\PackagePaths.h" goto incomplete
if not exist "..\Shared\SDK\vendor\cJSON.h" goto incomplete
if not exist "..\Shared\SDK\vendor\cJSON.c" goto incomplete
copy /b /y "%manifest%" "%stage%\plugin.json" >nul || goto write_error
if "%compiler%"=="mingw" goto mingw
if "%compiler%"=="zig" goto zig
call :msvc
if not errorlevel 1 goto publish
if "%compiler%"=="msvc" goto failed

:mingw
set "cc="
for %%C in (x86_64-w64-mingw32-gcc.exe gcc.exe) do if not defined cc set "cc=%%~$PATH:C"
if not defined cc goto no_mingw
"%cc%" -dumpmachine >"%work%\target.txt" 2>nul
if errorlevel 1 goto no_mingw
set "machine="
set /p "machine=" <"%work%\target.txt"
if /i not "%machine%"=="x86_64-w64-mingw32" goto no_mingw
echo Using MinGW-w64 from "%cc%".
"%cc%" -std=c11 -O2 -static -s ..\Shared\SDK\Package.c ..\Shared\SDK\vendor\cJSON.c -o "%packer%" -lm
if errorlevel 1 goto failed
"%cc%" -std=c11 -O2 -shared -static -s "%source%" -o "%dll%" -lshlwapi -ladvapi32 -lwinhttp -lcrypt32 -lbcrypt -lgdi32 -luser32 -lshell32
if errorlevel 1 goto failed
goto publish
:no_mingw
if "%compiler%"=="mingw" goto failed

:zig
set "zig="
for %%C in (zig.exe) do set "zig=%%~$PATH:C"
if defined zig goto run_zig
if not defined LOCALAPPDATA goto failed
set "cache=%LOCALAPPDATA%\GoldKingZ\BuildTools"
for %%C in (StreamPad-0.15.2 zig-x86_64-windows-0.15.2) do if not defined zig if exist "%cache%\%%C\zig.exe" if exist "%cache%\%%C\lib\std\std.zig" set "zig=%cache%\%%C\zig.exe"
if not defined zig goto failed
:run_zig
echo Using Zig from "%zig%".
"%zig%" cc -target x86_64-windows-gnu -std=c11 -O2 -s ..\Shared\SDK\Package.c ..\Shared\SDK\vendor\cJSON.c -o "%packer%"
if errorlevel 1 goto failed
"%zig%" cc -target x86_64-windows-gnu -std=c11 -O2 -shared -s "%source%" -o "%dll%" -lshlwapi -ladvapi32 -lwinhttp -lcrypt32 -lbcrypt -lgdi32 -luser32 -lshell32
if errorlevel 1 goto failed
goto publish

:msvc
set "clpath="
for %%C in (cl.exe) do set "clpath=%%~$PATH:C"
if defined clpath if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto compile_msvc
set "finder=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%finder%" goto compile_msvc
"%finder%" -latest -products * -version "[16.8,)" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath >"%work%\vs.txt"
set "vs="
set /p "vs=" <"%work%\vs.txt"
if not defined vs goto compile_msvc
if not exist "%vs%\Common7\Tools\VsDevCmd.bat" goto compile_msvc
set "VSCMD_START_DIR=%CD%"
call "%vs%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 -no_logo
if errorlevel 1 exit /b 1
for %%C in (cl.exe) do set "clpath=%%~$PATH:C"
:compile_msvc
if not defined clpath exit /b 1
echo Using Microsoft Visual C++ from "%clpath%".
"%clpath%" /nologo /std:c11 /utf-8 /O2 /MT /Fo"%work%\\" /Fe"%packer%" ..\Shared\SDK\Package.c ..\Shared\SDK\vendor\cJSON.c
if errorlevel 1 exit /b 1
"%clpath%" /nologo /std:c11 /utf-8 /O2 /MT /LD /Fo"%work%\plugin.obj" /Fe"%dll%" "%source%" /link /MACHINE:X64 /IMPLIB:"%work%\plugin.lib" shlwapi.lib advapi32.lib winhttp.lib crypt32.lib bcrypt.lib gdi32.lib user32.lib shell32.lib
if errorlevel 1 exit /b 1
exit /b 0

:publish
if not exist "%dll%" goto failed
if not exist "%packer%" goto failed
rem Keep compiler-generated import libraries and symbols out of the package.
move /y "%dll%" "%stage%\StreamPadPlugin.dll" >nul || goto write_error
echo Packaging files from plugin.json...
"%packer%" "%stage%\plugin.json" "%stage%"
if errorlevel 1 goto package_error
rem Promote only a complete package. A clean rebuild removes obsolete loose icons.
if not exist "%target%\" goto promote
if not exist "%target%\plugin.json" goto write_error
if not exist "%target%\StreamPadPlugin.dll" goto write_error
move /y "%target%" "%work%\previous" >nul || goto write_error
:promote
move /y "%stage%" "%target%" >nul || goto rollback
echo Built "%target%".
if exist "%target%\images\" echo Artwork: "%target%\images".
echo Copy "%target%" into "%%LOCALAPPDATA%%\StreamPad\Plugins".
set "result=0"
goto finish
:rollback
if not exist "%work%\previous\" goto write_error
move /y "%work%\previous" "%target%" >nul
if not errorlevel 1 goto write_error
echo Previous package retained in "%work%\previous".
set "work="
:write_error
echo Cannot write the plugin package. Check the folder and any locked files.
goto finish
:package_error
echo Check packageFiles in "%manifest%". Put plugin artwork in images/ and use paths like images/mixer.png.
goto finish
:incomplete
echo Missing "%source%", "%manifest%" or SDK files. Extract the full project.
goto finish
:failed
echo Build failed. Check the compiler output above.
echo Use Visual Studio C++ x64 with the Windows SDK, MinGW-w64 x64 or Zig.
:finish
if defined work if exist "%work%\" rmdir /s /q "%work%"
popd
if "%pauseBuild%"=="1" pause
exit /b %result%
