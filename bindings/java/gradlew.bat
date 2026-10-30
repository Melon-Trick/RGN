@echo off
rem Compatibility entry point: preserve the caller's working directory and arguments.
call "%~dp0..\..\gradlew.bat" %*
exit /b %ERRORLEVEL%
