#!/usr/bin/env bash
# 每 2 秒采样一次 Prometheus 告警规则状态（inactive / pending / firing），形成状态时间线
# 用法: poll_alerts.sh <持续秒数> <输出文件>
DUR=${1:-300}
OUT=${2:-/home/air/monitoring/data/alert_timeline.csv}
echo "timestamp,alertname,state" > "$OUT"
END=$((SECONDS + DUR))
while [ $SECONDS -lt $END ]; do
  TS=$(date '+%F %T')
  curl -s http://localhost:9090/api/v1/rules \
    | jq -r --arg ts "$TS" '.data.groups[].rules[] | select(.type=="alerting") | [$ts, .name, .state] | join(",")' >> "$OUT"
  sleep 2
done
