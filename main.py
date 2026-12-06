from arduino.app_bricks.web_ui import WebUI
from arduino.app_utils import App, Bridge

ui = WebUI()


def update_rgb(payload: dict):
  try:
    r = int(payload.get("r", 0))
    g = int(payload.get("g", 120))
    b = int(payload.get("b", 255))
    rainbow = 1 if payload.get("rainbow", False) else 0
    gamma_on = 1 if payload.get("gamma", True) else 0
    speed = int(payload.get("speed", 20))
    Bridge.call("set_rgb", r, g, b, rainbow, gamma_on, speed)
    return {"status": "ok"}
  except Exception as e:
    return {"status": "error", "detail": str(e)}


def read_telemetry():
  try:
    raw = Bridge.call("get_telemetry")
    parts = [float(x) for x in str(raw).split(",")]
    return {
        "shunt_mv": parts[0],
        "current_ma": parts[1],
        "power_mw": parts[2],
        "active_r": int(parts[3]),
        "active_g": int(parts[4]),
        "active_b": int(parts[5]),
    }
  except Exception as e:
    return {"status": "error", "detail": str(e)}


ui.expose_api("POST", "/rgb", update_rgb)
ui.expose_api("GET", "/telemetry", read_telemetry)

App.run()
