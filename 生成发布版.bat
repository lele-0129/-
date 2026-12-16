@echo off
chcp 65001 >nul
setlocal

set "ROOT=%~dp0"
echo 脚本已启动：%ROOT%

set "MSBUILD=D:\Visual Studio\Visual Studio 2022\Community\MSBuild\Current\Bin\amd64\MSBuild.exe"
if not exist "%MSBUILD%" set "MSBUILD=MSBuild.exe"

echo.
echo [1/3] 正在编译彩球排序 Release x64 ...
"%MSBUILD%" "%ROOT%彩球排序.sln" /t:Rebuild /p:Configuration=Release /p:Platform=x64 /p:UseSharedCompilation=false /v:minimal /nologo
if errorlevel 1 goto build_failed

echo.
echo [2/3] 正在生成免安装版 ...
if not exist "%ROOT%发布版" mkdir "%ROOT%发布版"
copy /Y "%ROOT%x64\Release\彩球排序.exe" "%ROOT%发布版\彩球排序.exe" >nul

echo.
echo [3/3] 正在生成安装包（需要 Inno Setup 6 或 7）...

rem 不用 for 遍历路径，避免 (x86) 中的括号被 CMD 误解析。
set "ISCC="
if exist "D:\Inno Setup 7\ISCC.exe" set "ISCC=D:\Inno Setup 7\ISCC.exe"
if exist "%ProgramFiles(x86)%\Inno Setup 7\ISCC.exe" set "ISCC=%ProgramFiles(x86)%\Inno Setup 7\ISCC.exe"
if exist "%ProgramFiles%\Inno Setup 7\ISCC.exe" set "ISCC=%ProgramFiles%\Inno Setup 7\ISCC.exe"
if exist "%LOCALAPPDATA%\Programs\Inno Setup 7\ISCC.exe" set "ISCC=%LOCALAPPDATA%\Programs\Inno Setup 7\ISCC.exe"
if exist "%USERPROFILE%\AppData\Local\Programs\Inno Setup 7\ISCC.exe" set "ISCC=%USERPROFILE%\AppData\Local\Programs\Inno Setup 7\ISCC.exe"
if exist "C:\Program Files (x86)\Inno Setup 7\ISCC.exe" set "ISCC=C:\Program Files (x86)\Inno Setup 7\ISCC.exe"
if exist "C:\Program Files\Inno Setup 7\ISCC.exe" set "ISCC=C:\Program Files\Inno Setup 7\ISCC.exe"
if exist "D:\Program Files (x86)\Inno Setup 7\ISCC.exe" set "ISCC=D:\Program Files (x86)\Inno Setup 7\ISCC.exe"
if exist "D:\Program Files\Inno Setup 7\ISCC.exe" set "ISCC=D:\Program Files\Inno Setup 7\ISCC.exe"
if exist "%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if exist "%ProgramFiles%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles%\Inno Setup 6\ISCC.exe"
if exist "%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe" set "ISCC=%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe"
if exist "%USERPROFILE%\AppData\Local\Programs\Inno Setup 6\ISCC.exe" set "ISCC=%USERPROFILE%\AppData\Local\Programs\Inno Setup 6\ISCC.exe"
if exist "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" set "ISCC=C:\Program Files (x86)\Inno Setup 6\ISCC.exe"
if exist "C:\Program Files\Inno Setup 6\ISCC.exe" set "ISCC=C:\Program Files\Inno Setup 6\ISCC.exe"
if exist "D:\Program Files (x86)\Inno Setup 6\ISCC.exe" set "ISCC=D:\Program Files (x86)\Inno Setup 6\ISCC.exe"
if exist "D:\Program Files\Inno Setup 6\ISCC.exe" set "ISCC=D:\Program Files\Inno Setup 6\ISCC.exe"
if defined ISCC goto have_iscc
where ISCC.exe >nul 2>&1
if not errorlevel 1 set "ISCC=ISCC.exe"

:have_iscc
if not defined ISCC goto no_iscc
if not exist "%ROOT%安装包" mkdir "%ROOT%安装包"
"%ISCC%" "%ROOT%安装脚本.iss"
if errorlevel 1 goto installer_failed

echo.
echo 全部完成！
echo 免安装版：%ROOT%发布版\彩球排序.exe
echo 安装包：  %ROOT%安装包\彩球排序_安装包_v1.0.0.exe
echo.
pause
exit /b 0

:no_iscc
echo.
echo 编译完成，但未检测到 Inno Setup 6/7，已跳过安装包生成。
echo 免安装版：%ROOT%发布版\彩球排序.exe
echo 若要生成安装包，请先安装 Inno Setup 6 或 7，然后重新运行本脚本。
echo.
pause
exit /b 0

:build_failed
echo.
echo 编译失败，请根据上方错误信息检查代码或 Visual Studio 安装。
echo 提示：如果在 VS 里能编译成功，也可以手动复制 x64\Release\彩球排序.exe 到 发布版 文件夹。
echo.
pause
exit /b 1

:installer_failed
echo.
echo 安装包生成失败，请检查 安装脚本.iss 或 Inno Setup 安装。
echo.
pause
exit /b 1
