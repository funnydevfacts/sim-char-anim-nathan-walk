@echo off
REM Build the Nathan animation plugin with standalone Build Tools (no IDE / no Insiders).
setlocal

set "N8RO_RELEASE=C:\N8RO"
set "N8RO_RELEASE_USER_SIM_PLUGINS=C:\N8RO\userPlugins\sim"

call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 (
  echo [Error] vcvars64 failed
  exit /b 1
)

msbuild "C:\N8RO\dev\samples\sim\sim-char-anim-nathan-walk\sim-char-anim-nathan-walk.vcxproj" /p:Configuration=Release /p:Platform=x64 /m /nologo /v:minimal
exit /b %errorlevel%
