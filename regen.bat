@echo off
set "UBT_PATH=C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe"
set "UPROJECT_PATH=%~dp0Test.uproject"

"%UBT_PATH%" -projectfiles -project="%UPROJECT_PATH%" -game -rocket -progress
pause