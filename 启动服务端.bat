@echo off
chcp 65001 >nul
echo 正在启动 MySQL 和云盘服务端...
wsl -d Ubuntu -u root -- bash -c "service mysql start 2>/dev/null; exit 0"
wsl -d Ubuntu -- bash -c "screen -dmS disk_server /mnt/d/桌面/云盘项目/server/build/disk_server"
timeout /t 2 /nobreak >nul
echo 服务端已启动！正在验证...
wsl -d Ubuntu -- bash -c "ss -tlnp | grep 8080"
echo.
echo 现在可以启动客户端了。
pause
