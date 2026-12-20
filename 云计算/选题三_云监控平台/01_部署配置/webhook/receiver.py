"""Alertmanager Webhook 接收器。

接收 Alertmanager 推送的告警 JSON，把每条告警（firing / resolved）追加写入
/data/alerts.jsonl，作为告警触发与恢复的原始证据。
"""
import json
import os
import time
from http.server import BaseHTTPRequestHandler, HTTPServer

LOG_FILE = "/data/alerts.jsonl"


def write_record(record):
    os.makedirs(os.path.dirname(LOG_FILE), exist_ok=True)
    record["received_at"] = time.strftime("%Y-%m-%d %H:%M:%S")
    with open(LOG_FILE, "a", encoding="utf-8") as fh:
        fh.write(json.dumps(record, ensure_ascii=False) + "\n")


class AlertHandler(BaseHTTPRequestHandler):
    def do_POST(self):
        length = int(self.headers.get("Content-Length", 0) or 0)
        raw = self.rfile.read(length) if length else b"{}"
        try:
            payload = json.loads(raw.decode("utf-8"))
            for alert in payload.get("alerts", []):
                labels = alert.get("labels", {})
                annotations = alert.get("annotations", {})
                write_record({
                    "status": alert.get("status"),
                    "alertname": labels.get("alertname"),
                    "severity": labels.get("severity"),
                    "instance": labels.get("instance") or labels.get("name", ""),
                    "summary": annotations.get("summary", ""),
                    "description": annotations.get("description", ""),
                    "startsAt": alert.get("startsAt"),
                    "endsAt": alert.get("endsAt"),
                })
        except Exception as exc:  # noqa: BLE001
            write_record({"error": str(exc), "raw": raw.decode("utf-8", "replace")[:500]})
        self.send_response(200)
        self.end_headers()
        self.wfile.write(b"ok")

    def do_GET(self):
        if self.path.startswith("/alerts"):
            data = b""
            if os.path.exists(LOG_FILE):
                with open(LOG_FILE, "rb") as fh:
                    data = fh.read()
            self.send_response(200)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.end_headers()
            self.wfile.write(data)
        else:
            self.send_response(200)
            self.end_headers()
            self.wfile.write(b"webhook receiver is running")

    def log_message(self, *args):  # 静默访问日志，避免刷屏
        return


if __name__ == "__main__":
    HTTPServer(("0.0.0.0", 5001), AlertHandler).serve_forever()
