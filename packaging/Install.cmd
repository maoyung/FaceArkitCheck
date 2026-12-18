@echo off
setlocal DisableDelayedExpansion
set "project=%~1"
if not defined project for /f "delims=" %%G in ('powershell.exe -NoProfile -STA -Command "Add-Type -AssemblyName System.Windows.Forms; $f=New-Object System.Windows.Forms.OpenFileDialog; $f.Filter='Unreal Project (*.uproject)|*.uproject'; if($f.ShowDialog() -eq 'OK'){$f.FileName}"') do set "project=%%G"
if not defined project exit /b 1
if not exist "%project%" goto fail
for %%G in ("%project%") do (
 if /i not "%%~xG"==".uproject" goto fail
 set "target=%%~dpGPlugins\FaceCapBlendshapeInspector"
)
if exist "%target%" (
 echo Already installed. No files changed.
 goto fail
)
robocopy "%~dp0Plugins\FaceCapBlendshapeInspector" "%target%" /E /R:1 /W:1 /NFL /NDL /NJH /NJS
if errorlevel 8 goto fail
echo Installed. Open UE 5.6.1 - Tools - FaceCap ARKit 52
pause
exit /b 0
:fail
echo Installation stopped. Check README.txt.
pause
exit /b 1
