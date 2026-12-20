#!/usr/bin/env bash
# 内存压测：申请并保持 500MB 内存 150 秒，验证 HostHighMemoryUsage 告警的触发与恢复
LOG=/home/air/monitoring/data/stress_host_mem.log
echo "[$(date '+%F %T')] START stress-ng --vm 1 --vm-bytes 500M --vm-keep --timeout 150s" >> "$LOG"
stress-ng --vm 1 --vm-bytes 500M --vm-keep --timeout 150s --metrics-brief >> "$LOG" 2>&1
echo "[$(date '+%F %T')] END" >> "$LOG"
