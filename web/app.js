/* AgriDry local UI. No external services, analytics, credentials, or actuator permission here. */
"use strict";
(() => {
  const $ = (id) => document.getElementById(id);
  const states = new Set([
    "setup",
    "drying",
    "paused",
    "target_reached",
    "finished",
    "fault",
  ]);
  let status = null,
    online = false,
    busy = false,
    polling = false,
    historyBusy = false;
  let history = [],
    chart = "weight",
    recipeDirty = false,
    temperatureDirty = false,
    toastTimer;
  const finite = (value) => typeof value === "number" && Number.isFinite(value);
  const fmt = (value, digits = 1) =>
    finite(value)
      ? value.toLocaleString(undefined, {
          minimumFractionDigits: digits,
          maximumFractionDigits: digits,
        })
      : "—";
  const duration = (seconds) =>
    finite(seconds)
      ? `${Math.floor(seconds / 3600)}h ${String(Math.floor((seconds % 3600) / 60)).padStart(2, "0")}m`
      : "—";
  const text = (id, value) => {
    $(id).textContent = value;
  };
  const token = () => $("controlToken").value.trim();
  const hasToken = () => /^[a-f0-9]{32}$/i.test(token());
  const canControl = () => online && !busy && hasToken();
  function toast(message, error = false) {
    clearTimeout(toastTimer);
    text("toast", message);
    $("toast").classList.toggle("error", error);
    $("toast").hidden = false;
    toastTimer = setTimeout(
      () => {
        $("toast").hidden = true;
      },
      error ? 9000 : 5000,
    );
  }
  async function request(path, options = {}) {
    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), 7000);
    try {
      const response = await fetch(path, {
        ...options,
        signal: controller.signal,
        credentials: "omit",
        cache: "no-store",
      });
      const data = await response.json();
      if (!response.ok)
        throw new Error(
          data.message || `Device returned HTTP ${response.status}.`,
        );
      return data;
    } finally {
      clearTimeout(timeout);
    }
  }
  function gates() {
    if (!status) return;
    const phase = status.state,
      ready = status.safety.ready,
      permitted = canControl();
    const show = {
      start: phase === "setup",
      pause: phase === "drying",
      resume: phase === "paused",
      finish: ["drying", "paused", "target_reached"].includes(phase),
      reset_fault: phase === "fault",
      new_batch: phase === "finished",
      silence: status.alarm,
    };
    for (const [id, visible] of Object.entries(show)) {
      $(id).hidden = !visible;
      $(id).disabled =
        !permitted ||
        (["start", "resume", "reset_fault"].includes(id) && !ready);
    }
    $("saveRecipe").disabled = !permitted || phase !== "setup";
    for (const id of ["initialMoisture", "finalMoisture", "setpoint"])
      $(id).disabled = phase !== "setup" || busy;
    const physicalCalibration =
      status.profile === "hardware" && phase === "setup";
    $("tare").disabled =
      !permitted || !physicalCalibration || !status.scale.connected;
    $("calibrate").disabled =
      !permitted || !physicalCalibration || !status.scale.connected;
    $("referenceMass").disabled = !physicalCalibration || busy;
    $("simulationCalibration").hidden = status.profile === "hardware";
    $("setClock").disabled = !permitted;
    $("liveSetpoint").disabled = !permitted;
    $("saveTemperature").disabled = !permitted;
    $("temperatureForm").hidden = !["drying", "paused"].includes(phase);
    $("continuePanel").hidden = phase !== "target_reached";
    $("continueButton").disabled =
      !permitted || !ready || status.batch.final_moisture_pct <= 5;
    for (const button of document.querySelectorAll("[data-demo]"))
      button.disabled = !permitted;
    text("tokenBadge", hasToken() ? "TOKEN ENTERED" : "READ ONLY");
  }
  function render(next) {
    const previous = status;
    status = next;
    document.body.dataset.phase = next.state;
    document.body.dataset.profile = next.profile;
    const e = next.environment,
      w = next.scale,
      b = next.batch,
      a = next.actuators;
    const headings = {
      setup: next.safety.ready
        ? "Ready when you are."
        : "Getting our bearings.",
      drying: "A little closer, every cycle.",
      paused: "A moment to pause.",
      target_reached: "The model target is reached.",
      finished: "Session carefully closed.",
      fault: "Let’s make this safe.",
    };
    const descriptions = {
      setup:
        "Check the initial moisture, load the cabinet, close the door, and wait for a stable scale. Start locks the batch’s starting mass.",
      drying:
        "Tracking air conditions and mass loss. The target needs 60 continuous seconds of stable weight and a closed door.",
      paused: `Heating is paused (${next.pause_reason.replaceAll("_", " ")}). Closing the door or clearing a fault does not resume heating; inspect conditions, then resume deliberately.`,
      target_reached:
        "Heating is off. This is a model-based weight target, not a moisture certification. Verify the product; finish or choose a lower target.",
      finished:
        "Heating is off. Export your process log before preparing a new batch. “Finished” is an operator action, not a food-safety result.",
      fault: `Latched fault: ${next.fault.replaceAll("_", " ")}. Resolve the cause and cool the chamber to at most 53 °C before resetting. Heating never resumes automatically.`,
    };
    text("sessionHeading", headings[next.state]);
    text("sessionDescription", descriptions[next.state]);
    text(
      "profileBadge",
      next.profile === "hardware" ? "HARDWARE PROFILE" : "SIMULATED READINGS",
    );
    text(
      "permission",
      a.outputs_enabled
        ? "ACTUATOR COMMANDS ENABLED — USE CAUTION"
        : "DISARMED · PHYSICAL OUTPUTS OFF",
    );
    $("permission").classList.toggle("armed", a.outputs_enabled);
    text(
      "readiness",
      next.safety.ready
        ? "Fresh instruments · door closed · scale stable"
        : "Check instruments, calibration, scale and interlocks",
    );
    text("weight", fmt(w.grams));
    text(
      "startWeight",
      finite(b.start_weight_g)
        ? `Start locked at ${fmt(b.start_weight_g)} g`
        : "Start weight not locked",
    );
    text(
      "scaleBadge",
      w.overload
        ? "OVERLOAD"
        : !w.connected
          ? "Scale offline"
          : !w.calibrated
            ? "Calibration needed"
            : w.stable
              ? "● Stable reading"
              : "Settling…",
    );
    text("insideTemp", fmt(e.inside_c));
    text("insideHumidity", `RH ${fmt(e.inside_rh_pct, 0)} %`);
    text(
      "outsideLabel",
      `Outside ${fmt(e.outside_c)} °C · ${fmt(e.outside_rh_pct, 0)} % RH`,
    );
    text("setpointLabel", `Setpoint ${fmt(b.setpoint_c, 0)} °C`);
    text("moisture", fmt(b.estimated_moisture_pct));
    text("moistureGoal", `Target ${fmt(b.final_moisture_pct)} %`);
    text("activeTime", duration(next.active_seconds));
    text("eta", duration(b.eta_seconds));
    text(
      "etaSource",
      next.state === "drying"
        ? b.eta_measured
          ? "Rolling mass-loss regression; forecast only."
          : b.eta_source === "insufficient_loss"
            ? "Not enough recent mass loss for a useful forecast."
            : "Initial 1.5% mass/hour assumption; forecast only."
        : "Forecast available while actively drying.",
    );
    text("heaterApplied", fmt(a.heater_applied_pct, 0));
    text("heaterRequest", `Requested ${fmt(a.heater_requested_pct, 0)} %`);
    text("heatPermission", a.heater_permitted ? "Permitted" : "Disabled");
    $("heaterBar").style.width =
      `${Math.max(0, Math.min(100, a.heater_applied_pct || 0))}%`;
    text("triangleIM", `${fmt(b.initial_moisture_pct)}%`);
    text("triangleStart", `${fmt(b.start_weight_g, 0)} g`);
    text("triangleTarget", `${fmt(b.target_weight_g)} g`);
    text("triangleDryMatter", `${fmt(b.dry_matter_g, 0)} g`);
    const progress = finite(b.progress_pct)
      ? Math.max(0, Math.min(100, b.progress_pct))
      : 0;
    text("progressLabel", `${progress.toFixed(0)}%`);
    $("progressBar").style.width = `${progress}%`;
    $("progressTrack").setAttribute("aria-valuenow", progress.toFixed(0));
    text(
      "doorStatus",
      next.safety.io_healthy
        ? next.safety.door_closed
          ? "● Closed"
          : "○ Open · heat inhibited"
        : "I/O unavailable",
    );
    text(
      "fanStatus",
      a.outputs_enabled
        ? a.fan1_applied
          ? "ON command"
          : "OFF command"
        : a.fan1_requested
          ? "Requested · disarmed"
          : "Disarmed",
    );
    text("airflowStatus", a.airflow_proven ? "Switch asserted*" : "Not proven");
    text(
      "storageStatus",
      `${next.storage.records}/${next.storage.capacity} · ${next.storage.mode === "eeprom" ? "EEPROM" : "RAM only"}${next.storage.damaged_records ? " · damaged entries" : ""}`,
    );
    text(
      "historyLabel",
      `${next.storage.records}/${next.storage.capacity} entries · ${next.storage.interval_seconds / 60} min sampling · ${next.storage.mode === "eeprom" ? "persistent" : "volatile"}`,
    );
    text(
      "calibrationBadge",
      w.calibrated ? "Scale calibrated" : "Calibration required",
    );
    text(
      "clock",
      finite(next.utc)
        ? `${new Date(next.utc * 1000).toLocaleString(undefined, { month: "short", day: "2-digit", hour: "2-digit", minute: "2-digit", timeZone: "UTC" })} UTC`
        : "UTC unavailable · uptime only",
    );
    $("faultBanner").hidden = next.state !== "fault";
    text("faultTitle", `Safety fault · ${next.fault.replaceAll("_", " ")}`);
    $("demoBanner").hidden = next.profile !== "desktop_demo";
    $("demoTools").hidden = next.profile !== "desktop_demo";
    if (!recipeDirty) {
      $("initialMoisture").value = b.initial_moisture_pct;
      $("finalMoisture").value = b.final_moisture_pct;
      $("setpoint").value = b.setpoint_c;
    }
    if (!temperatureDirty) $("liveSetpoint").value = b.setpoint_c;
    if (next.state === "target_reached" && previous?.state !== "target_reached")
      $("continueMoisture").value = Math.max(
        5,
        b.final_moisture_pct - 1,
      ).toFixed(1);
    $("continueMoisture").max = (b.final_moisture_pct - 0.1).toFixed(1);
    if (!finite(b.start_weight_g)) history = [];
    text(
      "chartNote",
      b.confirming_target
        ? "Confirming stable target · 60 seconds"
        : finite(b.start_weight_g)
          ? "Active drying time · not wall-clock time"
          : "Awaiting a batch",
    );
    gates();
    drawChart();
  }
  async function poll() {
    if (polling || document.hidden) return;
    polling = true;
    try {
      const next = await request("/api/status");
      if (
        next.schema !== 2 ||
        next.project !== "AgriDry" ||
        !states.has(next.state) ||
        !next.batch ||
        !next.environment ||
        !next.safety ||
        !next.scale ||
        !next.actuators ||
        !next.storage
      )
        throw new Error("Incompatible device status.");
      online = true;
      $("connection").className = "connection";
      $("connection").innerHTML = "<i></i> Local connection";
      $("offlineBanner").hidden = true;
      document.body.classList.remove("cached");
      render(next);
    } catch (_) {
      online = false;
      $("connection").className = "connection offline";
      $("connection").innerHTML = "<i></i> Disconnected";
      $("offlineBanner").hidden = false;
      document.body.classList.add("cached");
      gates();
    } finally {
      polling = false;
    }
  }
  async function loadHistory() {
    if (historyBusy || document.hidden) return;
    historyBusy = true;
    try {
      const result = await request("/api/history");
      if (Array.isArray(result.records)) {
        history = result.records.slice(-64);
        drawChart();
      }
    } catch (_) {
      /* Connection status is handled by poll(). */
    } finally {
      historyBusy = false;
    }
  }
  async function action(name, args = []) {
    if (!canControl()) {
      toast("Enter the per-boot control token and check the connection.", true);
      return;
    }
    if (
      name === "finish" &&
      !confirm(
        "Finish this session? This does not prove that the coffee is dry or safe for storage.",
      )
    )
      return;
    if (
      name === "new_batch" &&
      !confirm(
        "Download the CSV first. Preparing a new batch clears the current process log. Continue?",
      )
    )
      return;
    if (
      name === "tare" &&
      !confirm(
        "Is the cabinet EMPTY and actuator power disconnected? Tare changes the scale baseline.",
      )
    )
      return;
    busy = true;
    gates();
    try {
      const form = new URLSearchParams({ action: name });
      args.forEach((value, i) => form.set(["a", "b", "c"][i], String(value)));
      const result = await request("/api/action", {
        method: "POST",
        headers: { "X-AgriDry-Token": token() },
        body: form,
      });
      if (!result.accepted)
        throw new Error(result.message || "Action rejected.");
      if (name === "configure") recipeDirty = false;
      if (name === "temperature") temperatureDirty = false;
      toast(result.message || "Action accepted.");
    } catch (error) {
      toast(error.message, true);
    } finally {
      busy = false;
      await poll();
      await loadHistory();
      gates();
    }
  }
  function drawChart() {
    const canvas = $("trendChart"),
      context = canvas.getContext("2d");
    if (!context) return;
    const rect = canvas.getBoundingClientRect(),
      ratio = Math.min(window.devicePixelRatio || 1, 2);
    canvas.width = Math.max(1, Math.round(rect.width * ratio));
    canvas.height = Math.max(1, Math.round(rect.height * ratio));
    context.scale(ratio, ratio);
    const width = rect.width,
      height = rect.height;
    const rows = history.filter(
      (row) => Array.isArray(row) && row.length >= 8 && finite(row[0]),
    );
    if (status && finite(status.batch.start_weight_g))
      rows.push([
        status.active_seconds,
        status.scale.grams,
        status.environment.inside_c,
        status.environment.outside_c,
        null,
        status.utc,
        status.state,
        status.environment.fresh,
      ]);
    const column = chart === "weight" ? 1 : 2,
      data = rows.filter((row) => row[7] && finite(row[column]));
    $("chartEmpty").hidden = data.length > 0;
    text(
      "legendPrimary",
      chart === "weight" ? "Product mass" : "Chamber / outside air",
    );
    const target = status
      ? chart === "weight"
        ? status.batch.target_weight_g
        : status.batch.setpoint_c
      : null;
    const values = data.map((row) => row[column]);
    if (finite(target)) values.push(target);
    if (chart === "temperature")
      rows.forEach((row) => {
        if (row[7] && finite(row[3])) values.push(row[3]);
      });
    let low = values.length ? Math.min(...values) : 0,
      high = values.length ? Math.max(...values) : 100;
    const padding = Math.max((high - low) * 0.18, chart === "weight" ? 20 : 3);
    low = Math.max(0, low - padding);
    high += padding;
    const left = 43,
      right = width - 13,
      top = 18,
      bottom = height - 28;
    const maxTime = Math.max(60, ...data.map((row) => row[0]));
    const x = (value) => left + (value / maxTime) * (right - left),
      y = (value) => bottom - ((value - low) / (high - low)) * (bottom - top);
    context.font = "9px Arial";
    context.lineWidth = 1;
    for (let i = 0; i <= 4; i++) {
      const value = low + ((high - low) * i) / 4;
      context.strokeStyle = "#edf0e5";
      context.beginPath();
      context.moveTo(left, y(value));
      context.lineTo(right, y(value));
      context.stroke();
      context.fillStyle = "#a7b098";
      context.textAlign = "right";
      context.fillText(
        `${value.toFixed(0)}${chart === "weight" ? "g" : "°"}`,
        left - 9,
        y(value) + 3,
      );
    }
    context.textAlign = "center";
    for (let i = 0; i <= 4; i++)
      context.fillText(
        `${((maxTime * i) / 240).toFixed(0)}m`,
        x((maxTime * i) / 4),
        bottom + 18,
      );
    if (finite(target)) {
      context.strokeStyle = "#bdab7a";
      context.setLineDash([4, 5]);
      context.beginPath();
      context.moveTo(left, y(target));
      context.lineTo(right, y(target));
      context.stroke();
      context.setLineDash([]);
    }
    function line(index, color) {
      context.strokeStyle = color;
      context.lineWidth = 2;
      context.beginPath();
      let drawing = false;
      for (const row of rows) {
        if (!row[7] || !finite(row[index])) {
          drawing = false;
          continue;
        }
        if (drawing) context.lineTo(x(row[0]), y(row[index]));
        else context.moveTo(x(row[0]), y(row[index]));
        drawing = true;
      }
      context.stroke();
    }
    line(column, "#6f8e50");
    if (chart === "temperature") line(3, "#9cb4bd");
    if (data.length) {
      const last = data[data.length - 1];
      context.fillStyle = "#6f8e50";
      context.beginPath();
      context.arc(x(last[0]), y(last[column]), 3, 0, Math.PI * 2);
      context.fill();
    }
  }
  for (const button of document.querySelectorAll("[data-action]"))
    button.addEventListener("click", () => action(button.dataset.action));
  $("controlToken").addEventListener("input", gates);
  $("recipeForm").addEventListener("input", () => {
    recipeDirty = true;
  });
  $("liveSetpoint").addEventListener("input", () => {
    temperatureDirty = true;
  });
  $("recipeForm").addEventListener("submit", (event) => {
    event.preventDefault();
    if ($("recipeForm").reportValidity())
      action("configure", [
        $("initialMoisture").value,
        $("finalMoisture").value,
        $("setpoint").value,
      ]);
  });
  $("temperatureForm").addEventListener("submit", (event) => {
    event.preventDefault();
    if ($("temperatureForm").reportValidity())
      action("temperature", [$("liveSetpoint").value]);
  });
  $("calibrationForm").addEventListener("submit", (event) => {
    event.preventDefault();
    if ($("calibrationForm").reportValidity())
      action("calibrate", [$("referenceMass").value]);
  });
  $("tare").addEventListener("click", () => action("tare"));
  $("continueButton").addEventListener("click", () => {
    if ($("continueMoisture").reportValidity())
      action("continue", [$("continueMoisture").value]);
  });
  for (const [id, mode] of [
    ["weightChart", "weight"],
    ["temperatureChart", "temperature"],
  ])
    $(id).addEventListener("click", () => {
      chart = mode;
      $("weightChart").classList.toggle("selected", mode === "weight");
      $("temperatureChart").classList.toggle(
        "selected",
        mode === "temperature",
      );
      drawChart();
    });
  for (const link of document.querySelectorAll(".nav-item"))
    link.addEventListener("click", () => {
      for (const item of document.querySelectorAll(".nav-item"))
        item.classList.toggle("active", item === link);
    });
  $("setClock").addEventListener("click", async () => {
    if (!canControl()) return;
    busy = true;
    gates();
    try {
      const data = await request("/api/time", {
        method: "POST",
        headers: { "X-AgriDry-Token": token() },
        body: new URLSearchParams({ utc: Math.floor(Date.now() / 1000) }),
      });
      toast(data.message);
    } catch (error) {
      toast(error.message, true);
    } finally {
      busy = false;
      await poll();
      gates();
    }
  });
  $("demoConnect").addEventListener("click", async () => {
    try {
      const data = await request("/api/demo-token");
      if (data.virtual_only !== true || !/^[a-f0-9]{32}$/.test(data.token))
        throw new Error("Demo token endpoint unavailable.");
      $("controlToken").value = data.token;
      gates();
      toast("Virtual controls enabled. No physical device can be affected.");
    } catch (error) {
      toast(error.message, true);
    }
  });
  for (const button of document.querySelectorAll("[data-demo]"))
    button.addEventListener("click", async () => {
      if (!canControl() || status.profile !== "desktop_demo") return;
      busy = true;
      gates();
      try {
        const data = await request("/api/demo", {
          method: "POST",
          headers: { "X-AgriDry-Token": token() },
          body: new URLSearchParams({ scenario: button.dataset.demo }),
        });
        toast(data.message);
      } catch (error) {
        toast(error.message, true);
      } finally {
        busy = false;
        await poll();
        await loadHistory();
        gates();
      }
    });
  window.addEventListener("resize", drawChart);
  document.addEventListener("visibilitychange", () => {
    if (!document.hidden) {
      poll();
      loadHistory();
    }
  });
  poll().then(loadHistory);
  setInterval(poll, 2000);
  setInterval(loadHistory, 30000);
})();
