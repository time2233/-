#!/usr/bin/env bash
# 宿主机 CPU 压测：2 核满载 180 秒，用于验证 HostHighCpuUsage 告警的触发与恢复
LOG=/home/air/monitoring/data/stress_host_cpu.log
echo "[$(date '+%F %T')] START stress-ng --cpu 2 --timeout 180s" >> "$LOG"
stress-ng --cpu 2 --timeout 180s --metrics-brief >> "$LOG" 2>&1
echo "[$(date '+%F %T')] END" >> "$LOG"
