#!/bin/sh
# Collects system metrics for the /api/status endpoint
echo "uptime: $(cat /proc/uptime 2>/dev/null | awk '{print int($1/60)"min"}')"
echo "memory: $(free -m 2>/dev/null | grep Mem | awk '{print $3"/"$2"MB"}')"
echo "load: $(cat /proc/loadavg 2>/dev/null | awk '{print $1", "$2", "$3}')"
echo "disk: $(df -h / 2>/dev/null | tail -1 | awk '{print $3"/"$2" ("$5")"}')"
echo "cpu: $(cat /proc/cpuinfo 2>/dev/null | grep 'model name' | head -1 | cut -d: -f2 | sed 's/^ //')"
echo "processes: $(ps 2>/dev/null | wc -l)"
