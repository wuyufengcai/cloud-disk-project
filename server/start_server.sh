#!/bin/bash
export LD_LIBRARY_PATH=/usr/lib/x86_64-linux-gnu
nohup /mnt/d/桌面/云盘项目/server/build/disk_server > /tmp/disk_server.log 2>&1 &
echo "Server PID: $!"
