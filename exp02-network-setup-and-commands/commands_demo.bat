@echo off
echo === IPCONFIG ===
ipconfig /all
echo.
echo === ARP TABLE ===
arp -a
echo.
echo === ROUTE TABLE ===
route print
echo.
echo === NETSTAT ===
netstat -ano
echo.
echo === NBTSTAT ===
nbtstat -n
echo.
echo === NSLOOKUP ===
nslookup localhost
echo.
echo === TRACERT ===
tracert -d -h 3 127.0.0.1
echo.
echo === PING LOCALHOST ===
ping -n 2 127.0.0.1
pause
