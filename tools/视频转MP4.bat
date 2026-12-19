@echo off
chcp 65001 >nul
setlocal EnableDelayedExpansion
rem 热成像录像（.mjpeg）转 MP4：把 .mjpeg 文件或整个 DCIM 文件夹拖到本文件上；
rem 直接双击则转换本文件所在文件夹里的所有 .mjpeg。需要 ffmpeg（winget install Gyan.FFmpeg）
where ffmpeg >nul 2>nul
if errorlevel 1 (
  echo 没有找到 ffmpeg。请先在命令行运行：winget install Gyan.FFmpeg
  echo 安装后重新打开本工具。
  pause
  exit /b 1
)
set COUNT=0
if "%~1"=="" (
  for %%f in ("%~dp0*.mjpeg") do call :conv "%%~f"
) else (
  for %%a in (%*) do (
    if exist "%%~a\*" (
      for %%f in ("%%~a\*.mjpeg") do call :conv "%%~f"
    ) else (
      call :conv "%%~a"
    )
  )
)
echo.
echo 完成，共转换 !COUNT! 个视频（MP4 与原文件在同一文件夹）。
pause
exit /b 0

:conv
if %~z1 LSS 1024 (
  echo 跳过空文件：%~nx1
  exit /b 0
)
echo 正在转换：%~nx1
rem 模组录像为 320x240、每秒 25 帧的 MJPEG；放大到 640x480，H.264 编码
ffmpeg -hide_banner -loglevel error -y -f mjpeg -framerate 25 -i "%~1" -vf "scale=640:480:flags=lanczos" -c:v libx264 -pix_fmt yuv420p -crf 18 -movflags +faststart "%~dpn1.mp4"
if errorlevel 1 (
  echo   失败：%~nx1
) else (
  set /a COUNT+=1
)
exit /b 0
