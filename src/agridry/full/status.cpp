#include "status.h"
#include <cmath>
#include <cstdio>

namespace agridry {
namespace full {
namespace {
const char *b(bool value) {
    return value ? "true" : "false";
}
void num(char *out, float value, bool valid = true) {
    if (valid && std::isfinite(value) && std::fabs(value) < 1e9f)
        std::snprintf(out, 24, "%.2f", static_cast<double>(value));
    else
        std::snprintf(out, 24, "null");
}
bool complete(char *out, std::size_t size, int length) {
    if (length < 0 || static_cast<std::size_t>(length) >= size) {
        if (size)
            out[0] = '\0';
        return false;
    }
    return true;
}
} // namespace
bool formatStatus(char *out, std::size_t size, const Session &s, const StatusContext &c) {
    if (!out || !size)
        return false;
    const Reading &r = s.reading();
    const Recipe &recipe = s.recipe();
    const Demand d = s.demand();
    char n[17][24], utc[24];
    num(n[0], r.insideC, s.environmentReady(c.uptimeMs));
    num(n[1], r.insideRh, s.environmentReady(c.uptimeMs));
    num(n[2], r.outsideC, s.environmentReady(c.uptimeMs));
    num(n[3], r.outsideRh, s.environmentReady(c.uptimeMs));
    num(n[4], r.weightG, s.scaleReady(c.uptimeMs));
    num(n[5], s.startWeightG(), s.hasBatch());
    num(n[6], s.targetWeightG());
    num(n[7], s.dryMatterG(), s.hasBatch());
    num(n[8], s.estimatedMoisturePct(), s.scaleReady(c.uptimeMs));
    num(n[9], s.progressPct());
    num(n[10], s.etaSeconds());
    num(n[11], recipe.initialMoisturePct);
    num(n[12], recipe.finalMoisturePct);
    num(n[13], recipe.setpointC);
    num(n[14], d.heaterPct);
    num(n[15], c.heaterAppliedPct);
    num(n[16], r.maximumObservedC, r.environmentValid);
    if (c.utc)
        std::snprintf(utc, sizeof(utc), "%lu", static_cast<unsigned long>(c.utc));
    else
        std::snprintf(utc, sizeof(utc), "null");
    const char *profiles[] = {"simulated", "hardware", "desktop_demo"};
    const char *networks[] = {"disabled", "access_point", "station", "desktop"};
    const int length = std::snprintf(
        out, size,
        "{\"schema\":2,\"project\":\"AgriDry\",\"version\":\"0.2.0\",\"profile\":\"%s\","
        "\"state\":\"%s\",\"fault\":\"%s\",\"pause_reason\":\"%s\",\"uptime_ms\":%lu,\"active_"
        "seconds\":%lu,\"utc\":%s,\"alarm\":%s,"
        "\"environment\":{\"inside_c\":%s,\"inside_rh_pct\":%s,\"outside_c\":%s,\"outside_rh_pct\":"
        "%s,\"maximum_observed_c\":%s,\"fresh\":%s,\"primary_ok\":%s,\"backup_ok\":%s},"
        "\"scale\":{\"grams\":%s,\"connected\":%s,\"calibrated\":%s,\"stable\":%s,\"overload\":%s},"
        "\"batch\":{\"initial_moisture_pct\":%s,\"final_moisture_pct\":%s,\"setpoint_c\":%s,"
        "\"start_weight_g\":%s,\"target_weight_g\":%s,\"dry_matter_g\":%s,\"estimated_moisture_"
        "pct\":%s,\"progress_pct\":%s,\"eta_seconds\":%s,\"eta_measured\":%s,\"eta_source\":\"%s\","
        "\"confirming_target\":%s,\"estimate_only\":true},"
        "\"actuators\":{\"outputs_enabled\":%s,\"heater_permitted\":%s,\"heater_requested_pct\":%s,"
        "\"heater_applied_pct\":%s,\"fan1_requested\":%s,\"fan1_applied\":%s,\"fan2\":\"external_"
        "unmonitored\",\"airflow_proven\":%s},"
        "\"safety\":{\"door_closed\":%s,\"io_healthy\":%s,\"ready\":%s},"
        "\"storage\":{\"mode\":\"%s\",\"records\":%u,\"capacity\":%u,\"compactions\":%u,\"interval_"
        "seconds\":%lu,\"damaged_records\":%s},\"network\":{\"mode\":\"%s\"}}",
        profiles[static_cast<unsigned>(c.profile)], phaseName(s.phase()), problemName(s.problem()),
        s.pauseReason(), static_cast<unsigned long>(c.uptimeMs),
        static_cast<unsigned long>(s.activeSeconds()), utc, b(c.alarm), n[0], n[1], n[2], n[3],
        n[16], b(s.environmentReady(c.uptimeMs)), b(c.primarySensorOk), b(c.backupSensorOk), n[4],
        b(r.scaleConnected && static_cast<std::uint32_t>(c.uptimeMs - r.weightAtMs) <= 2000),
        b(r.calibrated), b(r.stable && s.scaleReady(c.uptimeMs)), b(r.overload), n[11], n[12],
        n[13], n[5], n[6], n[7], n[8], n[9], n[10], b(s.etaMeasured()),
        s.etaMeasured() ? "regression"
                        : (s.etaWindowReady() ? "insufficient_loss" : "initial_assumption"),
        b(s.targetConfirming()), b(c.outputsEnabled), b(c.heaterPermitted), n[14], n[15], b(d.fan),
        b(c.fanApplied), b(r.airflowProven), b(r.doorClosed),
        b(r.ioHealthy && static_cast<std::uint32_t>(c.uptimeMs - r.ioAtMs) <= 500),
        b(s.ready(c.uptimeMs)), c.storagePersistent ? "eeprom" : "ram", c.records,
        Journal::capacity, c.compactions, static_cast<unsigned long>(c.logIntervalSeconds),
        b(c.storageDamaged), networks[static_cast<unsigned>(c.network)]);
    return complete(out, size, length);
}
bool formatLogJson(char *out, std::size_t size, const LogRecord &r) {
    if (!out || !size)
        return false;
    char n[4][24], utc[24];
    num(n[0], r.weightG);
    num(n[1], r.insideC);
    num(n[2], r.outsideC);
    num(n[3], r.insideRh);
    if (r.utc)
        std::snprintf(utc, sizeof(utc), "%lu", static_cast<unsigned long>(r.utc));
    else
        std::snprintf(utc, sizeof(utc), "null");
    return complete(out, size,
                    std::snprintf(out, size, "[%lu,%s,%s,%s,%s,%s,\"%s\",%s]",
                                  static_cast<unsigned long>(r.activeSeconds), n[0], n[1], n[2],
                                  n[3], utc, phaseName(r.phase), b(r.valid)));
}
const char *csvHeader() {
    return "utc_epoch_s,active_seconds,weight_g,inside_c,outside_c,inside_rh_pct,heater_applied_"
           "pct,state,valid,assumed_initial_moisture_pct,estimated_moisture_pct\n";
}
bool formatLogCsv(char *out, std::size_t size, const LogRecord &r, const Session &s) {
    if (!out || !size)
        return false;
    char n[7][24], utc[24];
    num(n[0], r.weightG);
    num(n[1], r.insideC);
    num(n[2], r.outsideC);
    num(n[3], r.insideRh);
    num(n[4], r.heaterPct);
    num(n[5], s.recipe().initialMoisturePct);
    num(n[6], r.weightG > 0 ? (r.weightG - s.dryMatterG()) / r.weightG * 100 : -1,
        r.valid && s.hasBatch() && r.weightG >= s.dryMatterG());
    for (unsigned i = 0; i < 7; ++i)
        if (n[i][0] == 'n')
            n[i][0] = '\0';
    if (r.utc)
        std::snprintf(utc, sizeof(utc), "%lu", static_cast<unsigned long>(r.utc));
    else
        utc[0] = '\0';
    return complete(out, size,
                    std::snprintf(out, size, "%s,%lu,%s,%s,%s,%s,%s,%s,%s,%s,%s\n", utc,
                                  static_cast<unsigned long>(r.activeSeconds), n[0], n[1], n[2],
                                  n[3], n[4], phaseName(r.phase), r.valid ? "true" : "false", n[5],
                                  n[6]));
}
} // namespace full
} // namespace agridry
