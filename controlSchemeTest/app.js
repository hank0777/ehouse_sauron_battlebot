"use strict";

// Input and SVG display live here; drive and weapon algorithms live in server.py.
// USB axis indices depend on the device. Browser controls are not hardware safety.
const $ = (id) => document.getElementById(id);
const axisNames = ["CH1 X", "CH2 Y", "CH3 Z", "CH4 rotX", "CH5 rotY", "CH6 rotZ", "CH7 dial", "CH8 slider"];
const channelIds = {left_x: "left-x", left_y: "left-y", right_x: "right-x", right_y: "right-y"};
const defaults = {left_x: 3, left_y: 2, right_x: 0, right_y: 1};
const keys = new Set();
const mouse = {
  left: {active: false, pointerId: null, x: 50, y: 50},
  right: {active: false, pointerId: null, x: 50, y: 50},
};
let lastDevice = "";
let busy = false;

function setupMousePad(side) {
  const pad = $(`${side}-pad`);
  const dot = $(`${side}-dot`);
  const input = mouse[side];
  const move = (event) => {
    const rect = pad.getBoundingClientRect();
    const x = Math.max(0, Math.min(1, (event.clientX - rect.left - pad.clientLeft) / pad.clientWidth));
    const y = Math.max(0, Math.min(1, (event.clientY - rect.top - pad.clientTop) / pad.clientHeight));
    input.x = x * 100;
    input.y = (1 - y) * 100; // Mouse up is 100; USB axes inversion is independent.
    dot.style.left = `${x * 100}%`;
    dot.style.top = `${y * 100}%`;
  };
  const release = () => {
    if (!input.active) return;
    input.active = false;
    input.pointerId = null;
    input.x = input.y = 50;
    dot.style.left = dot.style.top = "50%";
  };
  pad.addEventListener("pointerdown", (event) => {
    if (event.pointerType !== "mouse" || event.button !== 0 || input.active) return;
    event.preventDefault();
    input.active = true;
    input.pointerId = event.pointerId;
    pad.setPointerCapture(event.pointerId);
    move(event);
  });
  pad.addEventListener("pointermove", (event) => {
    if (!input.active || event.pointerId !== input.pointerId) return;
    if (!(event.buttons & 1)) { release(); return; }
    move(event);
  });
  pad.addEventListener("pointerup", (event) => {
    if (event.pointerId === input.pointerId) release();
  });
  pad.addEventListener("pointercancel", (event) => {
    if (event.pointerId === input.pointerId) release();
  });
  pad.addEventListener("lostpointercapture", release);
  return release;
}

const releaseLeft = setupMousePad("left");
const releaseRight = setupMousePad("right");

function availablePads() {
  return Array.from(navigator.getGamepads?.() ?? []).filter(Boolean);
}

function refreshDevices() {
  const pads = availablePads();
  const current = $("gamepad").value;
  const signature = pads.map(p => `${p.index}:${p.id}:${p.axes.length}`).join("|");
  if (signature !== lastDevice) {
    $("gamepad").replaceChildren();
    if (!pads.length) $("gamepad").add(new Option("No controller detected", ""));
    for (const pad of pads) $("gamepad").add(new Option(`${pad.id} (${pad.axes.length} axes)`, pad.index));
    if (pads.some(p => String(p.index) === current)) $("gamepad").value = current;
    lastDevice = signature;
  }
  const pad = pads.find(p => String(p.index) === $("gamepad").value);
  const axisCount = pad?.axes.length ?? 4;
  for (const [channel, prefix] of Object.entries(channelIds)) {
    const select = $(`${prefix}-axis`);
    if (select.options.length === axisCount) continue;
    const previous = select.value;
    select.replaceChildren();
    for (let i = 0; i < axisCount; i++) select.add(new Option(`${i}: ${axisNames[i] ?? "axis"}`, i));
    if (axisCount) select.value = previous !== "" && Number(previous) < axisCount
      ? previous : String(Math.min(defaults[channel], axisCount - 1));
  }
  $("connection").textContent = pad ? `Connected: ${pad.id}` : "No USB joystick detected (keyboard available)";
  $("raw-axes").textContent = pad
    ? "Raw axes: " + pad.axes.map((v, i) => `${i}: ${v.toFixed(2)}`).join("   |   ")
    : "Raw axes: no controller connected.";
  return pad;
}

function normalized(axis, invert) {
  return Math.max(0, Math.min(100, 50 + (invert ? -1 : 1) * axis * 50));
}

function channelsFrom(pad) {
  const channels = {left_x: 50, left_y: 50, right_x: 50, right_y: 50};
  let active = false;
  let source = "Keyboard";
  if (pad) {
    for (const [channel, prefix] of Object.entries(channelIds)) {
      const axisIndex = Number($(`${prefix}-axis`).value);
      channels[channel] = normalized(pad.axes[axisIndex] ?? 0, $(`${prefix}-invert`).checked);
    }
    active = true;
    source = "USB joystick";
  } else {
    channels.left_x = 50 + 50 * (Number(keys.has("KeyD")) - Number(keys.has("KeyA")));
    channels.left_y = 50 + 50 * (Number(keys.has("KeyW")) - Number(keys.has("KeyS")));
    channels.right_x = 50 + 50 * (Number(keys.has("ArrowRight")) - Number(keys.has("ArrowLeft")));
    channels.right_y = 50 + 50 * (Number(keys.has("ArrowUp")) - Number(keys.has("ArrowDown")));
    active = keys.size > 0;
  }
  for (const side of ["left", "right"]) {
    if (!mouse[side].active) continue;
    channels[`${side}_x`] = mouse[side].x;
    channels[`${side}_y`] = mouse[side].y;
    active = true;
    source = pad ? "USB joystick + mouse" : "Mouse + keyboard";
  }
  return {
    channels, active, source,
    arm_channel: $("arm-channel").value,
    spinner_channel: $("spinner-channel").value,
    arm_invert: $("arm-invert").checked,
    spinner_invert: $("spinner-invert").checked,
    forward_only: $("forward-only").checked,
  };
}

function display(state) {
  const c = state.channels;
  $("bot").setAttribute("transform", `translate(${state.x} ${state.y}) rotate(${state.heading * 180 / Math.PI})`);
  $("weapon-arm").setAttribute("transform", `translate(260 290) rotate(${-state.arm_angle})`);
  $("spinner-mark").setAttribute("transform", `rotate(${state.spinner_phase})`);
  $("left-label").textContent = `${Math.round(state.left_motor)}%`;
  $("right-label").textContent = `${Math.round(state.right_motor)}%`;
  $("left-stick").textContent = `${c.left_x.toFixed(1)} / ${c.left_y.toFixed(1)}`;
  $("right-stick").textContent = `${c.right_x.toFixed(1)} / ${c.right_y.toFixed(1)}`;
  $("left-motor").textContent = `${state.left_motor.toFixed(1)}%`;
  $("right-motor").textContent = `${state.right_motor.toFixed(1)}%`;
  $("heading").textContent = `${(state.heading * 180 / Math.PI).toFixed(0)}°`;
  $("arm-angle").textContent = `${state.arm_angle.toFixed(1)}°`;
  $("arm-motor").textContent = `${state.arm_motor.toFixed(1)}%`;
  $("spinner-speed").textContent = `${state.spinner_speed.toFixed(1)}%`;
  $("source").textContent = state.active ? state.source : "Idle";
}

async function tick() {
  if (busy) return;
  busy = true;
  try {
    const pad = refreshDevices();
    const response = await fetch("/input", {
      method: "POST", headers: {"Content-Type": "application/json"},
      body: JSON.stringify(channelsFrom(pad)),
    });
    if (!response.ok) throw new Error(`HTTP ${response.status}`);
    display(await response.json());
  } catch (error) {
    $("connection").textContent = `Server unavailable: ${error.message}`;
    $("source").textContent = "Offline";
  } finally {
    busy = false;
  }
}

const controlKeys = new Set(["KeyW", "KeyS", "KeyA", "KeyD", "ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight"]);
window.addEventListener("keydown", (event) => {
  if (controlKeys.has(event.code) && !["SELECT", "INPUT", "TEXTAREA"].includes(document.activeElement?.tagName)) {
    event.preventDefault();
    keys.add(event.code);
  }
});
window.addEventListener("keyup", event => keys.delete(event.code));
window.addEventListener("blur", () => { keys.clear(); releaseLeft(); releaseRight(); });
$("reset").addEventListener("click", async () => {
  const response = await fetch("/reset", {method: "POST"});
  if (response.ok) display(await response.json());
});
refreshDevices();
setInterval(tick, 40);
