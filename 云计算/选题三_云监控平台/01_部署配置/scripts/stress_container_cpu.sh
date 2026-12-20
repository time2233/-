#!/usr/bin/env bash
# 容器 CPU 压测：启动一个限制 1 核的 stress 容器（约占整机 2 核算力的 50%，高于 40% 阈值）
LOG=/home/air/monitoring/data/stress_container_cpu.log
docker rm -f cpu-stress >/dev/null 2>&1 || true
echo "[$(date '+%F %T')] START container cpu-stress (--cpus=1, 180s)" >> "$LOG"
docker run --rm --name cpu-stress --cpus=1 polinux/stress stress --cpu 2 --timeout 180s >> "$LOG" 2>&1
echo "[$(date '+%F %T')] END container cpu-stress" >> "$LOG"
