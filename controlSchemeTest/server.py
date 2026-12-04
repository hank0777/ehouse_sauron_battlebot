"""Tank + hammer-saw sandbox. Keep server.py, index.html, app.js and style.css
in one folder. Run `python server.py` and visit http://127.0.0.1:8000.
Simulation ONLY: no motor controller, radio safety interlocks or hardware output.

Edit steering() for drive mixing/rates. Edit weapon_control() for arm and spinner
commands. The browser selects which normalized stick channel feeds each weapon
and offers independent weapon inversions. All channel inputs are 0..100; center
is 50. Arm command -100..100 is velocity, not target position. Arm angle is
measured counterclockwise from the rightward x-axis and clamped to 0..180
degrees. Spinner speed is signed in reversible mode; forward-only uses 0..100.
This is a single in-memory simulator, not a multi-user service.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import json
import math
import time

ROOT = Path(__file__).resolve().parent
HOST, PORT = "127.0.0.1", 8000
WORLD = 900.0
BOT_WIDTH, BOT_LENGTH = 96.0, 62.0
MAX_SPEED = 250.0
WHEEL_SPACING = 78.0
MAX_ARM_SPEED = 120.0       # degrees per second at full arm command
MAX_SPINNER_SPEED = 720.0   # degrees per second at full spinner command
INPUT_TIMEOUT = 0.3
CHANNELS = ("left_x", "left_y", "right_x", "right_y")


def initial_state():
    return {
        "x": 260.0, "y": 250.0, "heading": 0.0,
        "left_motor": 0.0, "right_motor": 0.0,
        "arm_angle": 45.0, "arm_motor": 0.0,
        "spinner_speed": 0.0, "spinner_phase": 0.0,
        "arm_channel": "left_y", "spinner_channel": "left_x",
        "arm_invert": False, "spinner_invert": False,
        "forward_only": False,
        "channels": {name: 50.0 for name in CHANNELS},
        "active": False, "source": "none",
    }


state = initial_state()
last_input = 0.0
last_step = time.monotonic()


def clamp(value, low, high):
    return max(low, min(high, value))


# ============== DRIVE EXPERIMENTS: edit steering() ==============
# These are the existing right-stick rate profile and movement functions.
# The browser chooses USB axes; steering() only receives normalized channels.
def steering(channels):
    MAXRATE = 100
    CENTERSENSITIVITY = 30
    EXPO = 0.7
    x = RateProfile(channels["right_x"], MAXRATE, CENTERSENSITIVITY, EXPO)
    y = RateProfile(channels["right_y"], MAXRATE, CENTERSENSITIVITY, EXPO)
    left, right = mvmt(x, y)
    return (left - 50.0) * 2, (right - 50.0) * 2


def RateProfile(inputValue: float, maxRate: float, centerSensitivity: float, expo: float) -> float:
    """Apply the existing fifth-power rate profile; return 0..100."""
    expo = clamp(expo, 0, 1)
    maxRate = clamp(maxRate, 0, 100)
    centerSensitivity = clamp(centerSensitivity, 0, 100)
    x = (clamp(inputValue, 0, 100) - 50) / 50
    output = centerSensitivity * x + (maxRate - centerSensitivity) * abs(x) * (expo * x**5 + (1 - expo) * x)
    return (output + 100) / 2


def mvmt(x: float, y: float) -> tuple:
    """Mix existing 0..100 right-stick x/y inputs into 0..100 left/right."""
    x, y = motor_to_working_values(x), motor_to_working_values(y)
    if x == y == 0.0:
        return 50.0, 50.0
    dx = int(x // abs(x)) if x else 0
    dy = int(y // abs(y)) if y else 0
    corner = vec((dx, dy))
    horizontal = abs(x) >= abs(y)
    side = vec((dx, 0) if horizontal else (0, dy))
    a, b = (abs(x), abs(y)) if horizontal else (abs(y), abs(x))
    left = side[0] * (a - b) + corner[0] * b
    right = side[1] * (a - b) + corner[1] * b
    return working_to_motor_values(left), working_to_motor_values(right)


def vec(direction: tuple) -> tuple:
    x, y = direction
    vector_table = [[(0, 1), (1, 1), (1, 0)],
                    [(-1, 1), (0, 0), (1, -1)],
                    [(-1, 0), (-1, -1), (0, -1)]]
    return vector_table[1 - y][x + 1]


def motor_to_working_values(value: float) -> float:
    return (value - 50) / 50


def working_to_motor_values(value: float) -> float:
    return value * 50 + 50


# ============== WEAPON EXPERIMENTS: edit weapon_control() ==============
# Return arm motor -100..100 and spinner speed percentage. Weapon inversion
# reverses its selected 0..100 input without changing drive or live stick values.
def weapon_control(channels, arm_channel, spinner_channel, forward_only,
                   arm_invert=False, spinner_invert=False):
    arm_input = channels[arm_channel]
    spinner_input = channels[spinner_channel]
    if arm_invert:
        arm_input = 100.0 - arm_input
    if spinner_invert:
        spinner_input = 100.0 - spinner_input
    arm = (arm_input - 50.0) * 2.0
    spinner = spinner_input if forward_only else (spinner_input - 50.0) * 2.0
    return arm, spinner


# ============== SIMULATION AND LOCAL HTTP SERVER ==============
def process_input(payload):
    global last_input
    incoming = payload.get("channels", {})
    channels = {}
    for name in CHANNELS:
        value = float(incoming.get(name, 50.0))
        if not math.isfinite(value):
            raise ValueError("Channels must be finite numbers")
        channels[name] = clamp(value, 0.0, 100.0)
    arm_channel = payload.get("arm_channel", "left_y")
    spinner_channel = payload.get("spinner_channel", "left_x")
    if arm_channel not in CHANNELS or spinner_channel not in CHANNELS:
        raise ValueError("Unknown weapon input channel")
    forward_only = payload.get("forward_only", False)
    arm_invert = payload.get("arm_invert", False)
    spinner_invert = payload.get("spinner_invert", False)
    if not all(isinstance(option, bool) for option in (forward_only, arm_invert, spinner_invert)):
        raise ValueError("Weapon mode and inversion must be checkbox booleans")
    active = payload.get("active") is True
    if active:
        left, right = steering(channels)
        arm, spinner = weapon_control(channels, arm_channel, spinner_channel,
                                      forward_only, arm_invert, spinner_invert)
        commands = (left, right, arm, spinner)
        if not all(math.isfinite(float(value)) for value in commands):
            raise ValueError("Motor commands must be finite")
        state["left_motor"] = clamp(float(left), -100.0, 100.0)
        state["right_motor"] = clamp(float(right), -100.0, 100.0)
        state["arm_motor"] = clamp(float(arm), -100.0, 100.0)
        state["spinner_speed"] = clamp(float(spinner), 0.0 if forward_only else -100.0, 100.0)
    else:
        state.update(left_motor=0.0, right_motor=0.0, arm_motor=0.0, spinner_speed=0.0)
    state.update(channels=channels, arm_channel=arm_channel,
                 spinner_channel=spinner_channel, forward_only=forward_only,
                 arm_invert=arm_invert, spinner_invert=spinner_invert,
                 active=active, source=str(payload.get("source", "none"))[:32])
    last_input = time.monotonic()


def step():
    global last_step
    now = time.monotonic()
    dt = clamp(now - last_step, 0.0, 0.05)
    last_step = now
    if now - last_input > INPUT_TIMEOUT:
        state.update(active=False, left_motor=0.0, right_motor=0.0,
                     arm_motor=0.0, spinner_speed=0.0)
    left_speed = state["left_motor"] / 100.0 * MAX_SPEED
    right_speed = state["right_motor"] / 100.0 * MAX_SPEED
    turn = (left_speed - right_speed) / WHEEL_SPACING * dt
    mid = state["heading"] + turn / 2.0
    travel = (left_speed + right_speed) / 2.0 * dt
    state["x"] += math.sin(mid) * travel
    state["y"] -= math.cos(mid) * travel
    state["heading"] = (state["heading"] + turn) % (2.0 * math.pi)
    a = state["heading"]
    margin_x = abs(math.cos(a)) * BOT_WIDTH / 2 + abs(math.sin(a)) * BOT_LENGTH / 2
    margin_y = abs(math.sin(a)) * BOT_WIDTH / 2 + abs(math.cos(a)) * BOT_LENGTH / 2
    state["x"] = clamp(state["x"], margin_x, WORLD - margin_x)
    state["y"] = clamp(state["y"], margin_y, WORLD - margin_y)
    state["arm_angle"] = clamp(state["arm_angle"] + state["arm_motor"] / 100.0 * MAX_ARM_SPEED * dt, 0.0, 180.0)
    state["spinner_phase"] = (state["spinner_phase"] + state["spinner_speed"] / 100.0 * MAX_SPINNER_SPEED * dt) % 360.0


class Handler(BaseHTTPRequestHandler):
    def reply(self, code, body, content_type="application/json; charset=utf-8"):
        self.send_response(code)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == "/state":
            step()
            return self.reply(200, json.dumps(state).encode())
        files = {"/": ("index.html", "text/html; charset=utf-8"),
                 "/app.js": ("app.js", "text/javascript; charset=utf-8"),
                 "/style.css": ("style.css", "text/css; charset=utf-8")}
        if self.path not in files:
            return self.reply(404, b"Not found", "text/plain")
        filename, content_type = files[self.path]
        try:
            self.reply(200, (ROOT / filename).read_bytes(), content_type)
        except FileNotFoundError:
            self.reply(404, b"Missing project file", "text/plain")

    def do_POST(self):
        if self.path not in ("/input", "/reset"):
            return self.reply(404, b"Not found", "text/plain")
        try:
            size = int(self.headers.get("Content-Length", "0"))
            if size < 0 or size > 4096:
                raise ValueError("Invalid request size")
            payload = json.loads(self.rfile.read(size)) if size else {}
            step()  # finish previous commands before accepting new ones
            if self.path == "/reset":
                state.update(x=260.0, y=250.0, heading=0.0,
                             arm_angle=45.0, spinner_phase=0.0,
                             left_motor=0.0, right_motor=0.0,
                             arm_motor=0.0, spinner_speed=0.0, active=False)
            else:
                process_input(payload)
            self.reply(200, json.dumps(state).encode())
        except (ValueError, TypeError, KeyError, OverflowError) as error:
            self.reply(400, json.dumps({"error": str(error)}).encode())


if __name__ == "__main__":
    print(f"Tank + hammer-saw simulator: http://{HOST}:{PORT}")
    print("Simulation only; no hardware motor output. Press Ctrl+C to stop.")
    ThreadingHTTPServer((HOST, PORT), Handler).serve_forever()
