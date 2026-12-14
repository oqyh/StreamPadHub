@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
call "..\Shared\build.bat" %*
set "rc=%ERRORLEVEL%"
popd
exit /b %rc%
