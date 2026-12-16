@echo off
chcp 65001 >nul
setlocal

set "ROOT=%~dp0"

echo 手动指定 Inno Setup 编译器生成安装包
echo.

if not exist "%ROOT%x64\Release\彩球排序.exe" (
    echo 未找到 x64\Release\彩球排序.exe
    echo 请先运行一次 生成发布版.bat 编译程序。
    echo.
    pause
    exit /b 1
)

echo 请把 ISCC.exe 文件从资源管理器拖到本窗口，然后按回车。
echo 它通常在 Inno Setup 安装目录里，例如：
echo D:\Inno Setup 7\ISCC.exe
echo.

set "ISCC="
set /p "ISCC=ISCC.exe 路径："
set "ISCC=%ISCC:"=%"

if not exist "%ISCC%" (
    echo.
    echo 路径无效或未找到该文件：%ISCC%
    echo.
    pause
    exit /b 1
)

if not exist "%ROOT%安装包" mkdir "%ROOT%安装包"

echo.
echo 正在生成安装包...
"%ISCC%" "%ROOT%安装脚本.iss"
if errorlevel 1 goto failed

echo.
echo 完成！
echo 安装包位置：%ROOT%安装包\彩球排序_安装包_v1.0.0.exe
echo.
pause
exit /b 0

:failed
echo.
echo 安装包生成失败，请检查 安装脚本.iss 是否正确。
echo.
pause
exit /b 1
