#!/bin/bash
set -e

# Start MySQL
service mysql start 2>&1

# Try common auth methods
if mysql -e "SELECT 1;" 2>/dev/null; then
    # No password needed (auth_socket)
    mysql -e "ALTER USER 'root'@'localhost' IDENTIFIED WITH mysql_native_password BY '123456'; FLUSH PRIVILEGES;"
elif mysql -u root -p123456 -e "SELECT 1;" 2>/dev/null; then
    # Password already set
    :
else
    # Need to skip grant tables
    service mysql stop 2>/dev/null || true
    mkdir -p /var/run/mysqld
    chown mysql:mysql /var/run/mysqld
    mysqld_safe --skip-grant-tables --skip-networking &
    sleep 3
    mysql -e "FLUSH PRIVILEGES; ALTER USER 'root'@'localhost' IDENTIFIED WITH mysql_native_password BY '123456'; FLUSH PRIVILEGES;"
    mysqladmin -u root -p123456 shutdown 2>/dev/null
    sleep 2
    service mysql start 2>&1
fi

# Initialize database
mysql -u root -p123456 -e "SOURCE /mnt/d/桌面/云盘项目/server/src/sql/schema.sql" 2>&1

# Create storage directory
mkdir -p /disk
chmod 777 /disk

echo "=== Database initialized successfully ==="
mysql -u root -p123456 -e "USE disk; SHOW TABLES;"
