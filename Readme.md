# Linux System Monitor (C++)

Lightweight real-time Linux system monitor written in C++.  
Reads kernel statistics from `/proc` to display CPU usage, memory usage, process count and uptime.

## Features
- CPU usage computed via delta sampling of `/proc/stat`
- Memory usage from `/proc/meminfo`
- Process count (counts numeric directories in `/proc`)
- Uptime from `/proc/uptime`
- ANSI terminal output with 1-second refresh

## Requirements
- Linux (Ubuntu/CentOS or similar)
- g++ (C++11 or later)
- GNU coreutils (for process counting via `ls`)

## Build & Run
```bash
# clone (if using my repo)
git clone https://github.com/<your-username>/linux-system-monitor.git
cd linux-system-monitor

# build
g++ system_monitor.cpp -std=c++11 -O2 -o monitor

# run
./monitor
