@echo off
rem Run this once before opening the project. It makes the walk clips from your own Unreal Engine 5.9.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup\get_walk_clips.ps1"
pause
