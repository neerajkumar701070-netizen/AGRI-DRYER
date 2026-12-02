"""Validation shared by the JSONL validator and CSV converter.

Only telemetry objects are accepted by default. In mixed mode, well-formed
non-telemetry JSON objects (boot/ack/help/error) are ignored.
"""

import json
import math

FIELDS = (
    "type", "uptime_ms", "sensor_mode", "state", "fault", "sensor_ok", "sensor_age_ms",
    "chamber_c", "chamber_rh_pct", "ambient_c", "ambient_rh_pct", "fan_requested",
    "heater_requested", "outputs_enabled", "fan_output", "heater_output",
)
BOOL_FIELDS = (
    "sensor_ok", "fan_requested", "heater_requested", "outputs_enabled", "fan_output", "heater_output",
)
SENSOR_FIELDS = ("chamber_c", "chamber_rh_pct", "ambient_c", "ambient_rh_pct")
FAULTS = {"none", "configuration", "invalid_sensor", "stale_sensor", "over_temperature", "run_timeout"}


def _require(condition, message):
    if not condition:
        raise ValueError(message)


def _uint32(value):
    return type(value) is int and 0 <= value <= 0xFFFFFFFF


def _finite_number(value):
    if type(value) not in (int, float):
        return False
    try:
        return math.isfinite(value)
    except OverflowError:
        return False


def validate(record):
    """Return record unchanged, or raise ValueError for an invalid/inconsistent object."""
    _require(isinstance(record, dict), "expected a JSON object")
    _require(set(record) == set(FIELDS), "telemetry fields do not match the documented schema")
    _require(record["type"] == "telemetry", "type must be telemetry")
    _require(_uint32(record["uptime_ms"]), "uptime_ms must be an unsigned 32-bit integer")
    _require(record["sensor_mode"] in ("simulated", "hardware"), "unknown sensor_mode")
    _require(record["state"] in ("idle", "running", "fault"), "unknown state")
    _require(isinstance(record["fault"], str) and record["fault"] in FAULTS, "unknown fault")
    _require((record["state"] == "fault") == (record["fault"] != "none"), "state/fault mismatch")
    for field in BOOL_FIELDS:
        _require(type(record[field]) is bool, f"{field} must be a JSON boolean")
    age = record["sensor_age_ms"]
    _require(age is None or _uint32(age), "sensor_age_ms must be null or an unsigned 32-bit integer")
    for field in SENSOR_FIELDS:
        _require(record[field] is None or _finite_number(record[field]), f"{field} must be finite or null")
    if record["sensor_ok"]:
        _require(age is not None, "a healthy sensor requires a sample age")
        for field in SENSOR_FIELDS:
            _require(_finite_number(record[field]), f"healthy sensor missing {field}")
        for field in ("chamber_c", "ambient_c"):
            _require(-20 <= record[field] <= 80, f"{field} is outside supported sensor range")
        for field in ("chamber_rh_pct", "ambient_rh_pct"):
            _require(0 <= record[field] <= 100, f"{field} is outside supported sensor range")
    if record["sensor_mode"] == "simulated":
        _require(not record["outputs_enabled"], "simulated data must never arm physical outputs")
    _require(record["fan_output"] == (record["outputs_enabled"] and record["fan_requested"]),
             "fan_output is inconsistent with output permission/request")
    _require(record["heater_output"] == (record["outputs_enabled"] and record["heater_requested"]),
             "heater_output is inconsistent with output permission/request")
    _require(not (record["fan_requested"] and record["heater_requested"]),
             "fan and heater must not be requested simultaneously")
    if record["state"] == "idle":
        _require(not record["fan_requested"] and not record["heater_requested"], "idle outputs must be off")
    if record["state"] == "fault":
        _require(record["fan_requested"] and not record["heater_requested"], "fault must request cooling, not heat")
    return record


def _reject_constant(value):
    raise ValueError(f"non-standard JSON constant: {value}")


def _unique_object(pairs):
    result = {}
    for key, value in pairs:
        _require(key not in result, f"duplicate JSON key: {key}")
        result[key] = value
    return result


def iter_records(stream, mixed=False):
    """Yield validated telemetry; report the physical line number on any error."""
    for line_number, line in enumerate(stream, 1):
        if not line.strip():
            continue
        try:
            record = json.loads(line, parse_constant=_reject_constant, object_pairs_hook=_unique_object)
            _require(isinstance(record, dict), "expected a JSON object")
            if mixed and record.get("type") != "telemetry":
                continue
            yield validate(record)
        except (ValueError, TypeError) as error:
            raise ValueError(f"line {line_number}: {error}") from error
