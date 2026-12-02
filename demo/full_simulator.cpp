// Desktop-only JSON-line bridge. Uses the production portable session/scale/journal code.
#include "session.h"
#include "scale.h"
#include "journal.h"
#include "commands.h"
#include "status.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace agridry::full;
namespace {
Session session;
ScaleFilter scale;
Journal journal;
Reading current;
std::uint32_t nowMs = 0, lastRecordMs = 0;
std::uint32_t baseUtc = static_cast<std::uint32_t>(std::time(nullptr));
float mass = 1000;
bool openDoor = false, overheat = false, lostSensor = false, alarm = false;

void record() {
    if (!session.hasBatch())
        return;
    LogRecord r;
    r.utc = baseUtc + nowMs / 1000;
    r.activeSeconds = session.activeSeconds();
    r.phase = session.phase();
    r.weightG = current.weightG;
    r.insideC = current.insideC;
    r.outsideC = current.outsideC;
    r.insideRh = current.insideRh;
    r.valid = session.environmentReady(nowMs) && session.scaleReady(nowMs);
    r.heaterPct = 0;
    journal.append(r, session.saved());
    lastRecordMs = nowMs;
}
void transition(Phase before) {
    if (before == session.phase())
        return;
    if (session.phase() == Phase::Fault || session.phase() == Phase::TargetReached)
        alarm = true;
    if (session.phase() == Phase::Drying || session.phase() == Phase::Finished ||
        session.phase() == Phase::Setup)
        alarm = false;
    record();
}
void advance(std::uint32_t milliseconds) {
    while (milliseconds) {
        const std::uint32_t step = std::min<std::uint32_t>(100, milliseconds);
        milliseconds -= step;
        nowMs += step;
        const Phase before = session.phase();
        session.update(current, nowMs); // Check old-sample freshness first.
        if (session.phase() == Phase::Setup && !session.hasBatch())
            mass = 1000;
        if (session.phase() == Phase::Drying)
            mass = std::fmax(session.targetWeightG() - 2, mass - static_cast<float>(step) * .002f);
        scale.push(static_cast<std::int32_t>(std::lround(mass * 100)), nowMs);
        current.weightG = scale.grams();
        current.weightAtMs = scale.sampledAtMs();
        current.scaleConnected = scale.connected(nowMs);
        current.calibrated = scale.calibration().calibrated;
        current.stable = scale.stable(nowMs);
        current.overload = scale.overload();
        current.insideC = current.maximumObservedC =
            overheat ? 60
                     : (session.phase() == Phase::Drying ? session.recipe().setpointC - .5f : 30);
        current.insideRh = 70;
        current.outsideC = 28;
        current.outsideRh = 50;
        current.environmentValid = !lostSensor;
        current.environmentAtMs = current.ioAtMs = nowMs;
        current.ioHealthy = true;
        current.doorClosed = !openDoor;
        current.airflowProven = true;
        session.update(current, nowMs);
        transition(before);
        if (session.phase() == Phase::Drying &&
            static_cast<std::uint32_t>(nowMs - lastRecordMs) >= journal.intervalSeconds() * 1000UL)
            record();
    }
}
std::string status() {
    StatusContext context;
    context.profile = StatusContext::Profile::Desktop;
    context.network = StatusContext::Network::Desktop;
    context.uptimeMs = nowMs;
    context.utc = baseUtc + nowMs / 1000;
    context.records = journal.count();
    context.primarySensorOk = !lostSensor;
    context.backupSensorOk = !lostSensor;
    context.alarm = alarm;
    context.compactions = journal.compactions();
    context.logIntervalSeconds = journal.intervalSeconds();
    char buffer[2400];
    if (!formatStatus(buffer, sizeof(buffer), session, context))
        return "{\"error\":\"status_buffer\"}";
    return buffer;
}
std::string escaped(const std::string &value) {
    std::string result;
    for (char ch : value) {
        if (ch == '\n')
            result += "\\n";
        else if (ch == '\r')
            result += "\\r";
        else if (ch == '\"')
            result += "\\\"";
        else if (ch == '\\')
            result += "\\\\";
        else
            result += ch;
    }
    return result;
}
std::string run(const std::string &line) {
    std::istringstream input(line);
    std::string name, extra;
    input >> name;
    if (name == "status")
        return status();
    if (name == "advance") {
        unsigned duration = 0;
        if (!(input >> duration) || duration > 600000 || input >> extra)
            return "{\"accepted\":false}";
        advance(duration);
        return status();
    }
    if (name == "history") {
        std::string output = "{\"records\":[";
        bool first = true;
        for (unsigned i = 0; i < journal.count(); ++i) {
            LogRecord r;
            char row[240];
            if (journal.get(i, r) && formatLogJson(row, sizeof(row), r)) {
                if (!first)
                    output += ',';
                output += row;
                first = false;
            }
        }
        return output + "],\"damaged_records\":false}";
    }
    if (name == "csv") {
        std::string output = csvHeader();
        for (unsigned i = 0; i < journal.count(); ++i) {
            LogRecord r;
            char row[280];
            if (journal.get(i, r) && formatLogCsv(row, sizeof(row), r, session))
                output += row;
        }
        return "{\"csv\":\"" + escaped(output) + "\"}";
    }
    if (name == "clock") {
        std::uint64_t epoch = 0;
        if (!(input >> epoch) || input >> extra || epoch < 1704067200ULL || epoch > 4102444799ULL)
            return "{\"accepted\":false}";
        baseUtc = static_cast<std::uint32_t>(epoch) - nowMs / 1000;
        return "{\"accepted\":true,\"message\":\"Synthetic UTC clock updated.\"}";
    }
    if (name == "scenario") {
        std::string scenario;
        input >> scenario;
        if (scenario == "door_open")
            openDoor = true;
        else if (scenario == "overheat")
            overheat = true;
        else if (scenario == "sensor_loss")
            lostSensor = true;
        else if (scenario == "restore") {
            openDoor = overheat = lostSensor = false;
        } else if (scenario == "advance") {
            advance(600000);
            return "{\"accepted\":true,\"message\":\"Advanced ten virtual minutes using 100 ms "
                   "control steps.\"}";
        } else
            return "{\"accepted\":false,\"message\":\"Unknown demo scenario.\"}";
        advance(100);
        return "{\"accepted\":true,\"message\":\"Synthetic conditions updated; safety faults "
               "remain latched until explicitly reset.\"}";
    }
    if (name == "action") {
        std::string actionName;
        input >> actionName;
        Command command;
        if (!actionFromName(actionName.c_str(), command.action))
            return "{\"accepted\":false,\"message\":\"Unknown action.\"}";
        const unsigned required =
            command.action == Action::Configure
                ? 3
                : (command.action == Action::Continue || command.action == Action::Calibrate ||
                           command.action == Action::Temperature
                       ? 1
                       : 0);
        float *args[] = {&command.first, &command.second, &command.third};
        for (unsigned i = 0; i < required; ++i) {
            std::string value;
            if (!(input >> value) || !parseFiniteNumber(value.c_str(), *args[i]))
                return "{\"accepted\":false,\"message\":\"Invalid numeric parameter.\"}";
        }
        if (input >> extra)
            return "{\"accepted\":false,\"message\":\"Unexpected parameter.\"}";
        const Phase before = session.phase();
        const auto result = execute(session, scale, command, nowMs);
        if (result.accepted) {
            if (command.action == Action::Silence)
                alarm = false;
            if (result.newBatch) {
                journal.clear(session.saved());
                mass = 1000;
                alarm = false;
                Calibration c = scale.calibration();
                scale.restore(c);
                advance(4000);
            } else
                transition(before);
        }
        return std::string("{\"accepted\":") + (result.accepted ? "true" : "false") +
               ",\"message\":\"" + result.message + "\"}";
    }
    return "{\"accepted\":false,\"message\":\"Unknown command.\"}";
}
} // namespace
int main() {
    Calibration calibration;
    calibration.countsPerGram = 100;
    calibration.calibrated = calibration.tared = true;
    scale.restore(calibration);
    journal.begin(StorageIO());
    advance(4000);
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "quit")
            break;
        if (line.size() > 256)
            std::cout << "{\"accepted\":false}" << std::endl;
        else
            std::cout << run(line) << std::endl;
    }
    return 0;
}
