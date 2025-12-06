// system_monitor.cpp
// Lightweight real-time Linux System Monitor (C++)
// Reads /proc/stat, /proc/meminfo, /proc/uptime and prints CPU, Memory and Uptime.

#include <iostream>
#include <fstream>
#include <string>
#include <unistd.h>
#include <chrono>
#include <thread>
#include <vector>
#include <sstream>

using namespace std;

struct CpuTimes {
    long long idleTime;
    long long totalTime;
};

CpuTimes parseCpuLine() {
    ifstream file("/proc/stat");
    string line;
    getline(file, line);
    // Expected line starts with "cpu  "
    stringstream ss(line);
    string cpu;
    long long user=0, nicev=0, systemv=0, idle=0, iowait=0, irq=0, softirq=0, steal=0, guest=0, guest_nice=0;
    ss >> cpu >> user >> nicev >> systemv >> idle >> iowait >> irq >> softirq >> steal >> guest >> guest_nice;
    long long idleTime = idle + iowait;
    long long nonIdle = user + nicev + systemv + irq + softirq + steal;
    long long total = idleTime + nonIdle;
    return {idleTime, total};
}

float getCPUUsage() {
    static CpuTimes last = {0,0};
    CpuTimes current = parseCpuLine();

    long long totalDiff = current.totalTime - last.totalTime;
    long long idleDiff = current.idleTime - last.idleTime;

    last = current;

    if (totalDiff == 0) return 0.0f;
    float cpuPercentage = (1.0f - (float)idleDiff / (float)totalDiff) * 100.0f;
    if (cpuPercentage < 0) cpuPercentage = 0;
    if (cpuPercentage > 100) cpuPercentage = 100;
    return cpuPercentage;
}

float getMemoryUsage() {
    ifstream file("/proc/meminfo");
    string key;
    long long totalMem = 0, freeMem = 0, availMem = 0, buffers = 0, cached = 0;

    while (file >> key) {
        if (key == "MemTotal:") { file >> totalMem; }
        else if (key == "MemAvailable:") { file >> availMem; }
        else if (key == "MemFree:") { file >> freeMem; }
        else {
            // skip remainder of the line
            string rest;
            getline(file, rest);
        }
    }

    if (totalMem == 0) return 0.0f;
    float usedPerc = (1.0f - (float)availMem / (float)totalMem) * 100.0f;
    if (usedPerc < 0) usedPerc = 0;
    if (usedPerc > 100) usedPerc = 100;
    return usedPerc;
}

string getUptime() {
    ifstream file("/proc/uptime");
    double uptimeSeconds = 0.0;
    file >> uptimeSeconds;
    int hrs = (int)uptimeSeconds / 3600;
    int mins = ((int)uptimeSeconds % 3600) / 60;
    int secs = (int)uptimeSeconds % 60;
    char buf[32];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", hrs, mins, secs);
    return string(buf);
}

int getProcessCount() {
    // count directories in /proc that are numeric (PIDs)
    int count = 0;
    // Using /proc as a simple mechanism without dirent for simplicity
    // recommended to use dirent in production; here we parse /proc entries via system command fallback
    // but we'll use std::ifstream to /proc for robustness is limited; so fallback to "ls /proc | grep -E '^[0-9]+' | wc -l"
    FILE* pipe = popen("ls /proc | grep -E '^[0-9]+' | wc -l", "r");
    if (!pipe) return 0;
    char buffer[128];
    string result = "";
    while (fgets(buffer, sizeof buffer, pipe) != nullptr) {
        result += buffer;
    }
    pclose(pipe);
    try {
        count = stoi(result);
    } catch (...) {
        count = 0;
    }
    return count;
}

int main(int argc, char** argv) {
    cout << "Lightweight Real-time Linux System Monitor (C++)\n";
    cout << "Press Ctrl+C to exit\n\n";

    // Warmup: initialize last CPU snapshot
    parseCpuLine();
    // small sleep to ensure meaningful first delta
    this_thread::sleep_for(chrono::milliseconds(200));

    while (true) {
        float cpu = getCPUUsage();
        float mem = getMemoryUsage();
        string up = getUptime();
        int procs = getProcessCount();

        // Clear screen (POSIX)
        cout << "\033[2J\033[H"; // ANSI escape to clear screen and goto home
        cout << "=== System Monitor ===\n";
        cout << "CPU Usage     : " << fixed << setprecision(2) << cpu << " %\n";
        cout << "Memory Usage  : " << fixed << setprecision(2) << mem << " %\n";
        cout << "Processes     : " << procs << "\n";
        cout << "Uptime        : " << up << "\n";
        cout << "\nUpdated every 1 second. (Ctrl+C to stop)\n";

        this_thread::sleep_for(chrono::seconds(1));
    }
    return 0;
}
