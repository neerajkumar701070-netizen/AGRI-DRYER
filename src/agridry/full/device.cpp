#include "../build_profile.h"
#if defined(AGRIDRY_FULL_FEATURES) && AGRIDRY_FULL_FEATURES
#include <Arduino.h>
#include "device.h"
#include "config.h"
#include "hardware.h"
#include <cstdio>
#include <cstring>

namespace agridry {
namespace full {
Application application;
Application::Application() : session(settings::limits()) {}

void Application::begin() {
#if AGRIDRY_FULL_HARDWARE && defined(ARDUINO_ARCH_ESP8266)
    Serial.begin(115200, SERIAL_8N1,
                 SERIAL_TX_ONLY); // RX/GPIO3 is outdoor DHT; external USB-UART TX must be isolated
                                  // in hardware.
#else
    Serial.begin(115200);
#endif
    hardwareBegin(scale, journal);
    if (journal.recovered())
        session.restore(journal.session(), millis());
    lastPhase_ = session.phase();
    hardwareApply(session.demand(), false, millis());
    networkBegin();
    Serial.println(F(
        "{\"type\":\"boot\",\"project\":\"AgriDry\",\"version\":\"0.2.0\",\"profile\":\"full\"}"));
    if (!settings::hardware)
        Serial.println(F("Simulation only: heater/fan power outputs are disabled."));
    if (journal.recovered())
        Serial.println(
            F("Saved session restored without resuming heating. Inspect readings before RESUME."));
}
StatusContext Application::context() const {
    StatusContext c;
    c.uptimeMs = millis();
    c.utc = clockUtc();
    c.records = journal.count();
    c.compactions = journal.compactions();
    c.logIntervalSeconds = journal.intervalSeconds();
    c.storagePersistent = journal.persistent();
    c.storageDamaged = journal.damagedRecords();
    c.alarm = alarm_;
    hardwareContext(c);
    networkContext(c);
    return c;
}
void Application::silence() {
    alarm_ = false;
}
void Application::record() {
    // EEPROM page writes / compaction may block. Remove heat before touching storage;
    // the next safety pass checks OLD timestamps before applying any new heat demand.
    const float loggedHeat = context().heaterAppliedPct;
    Demand safe = session.demand();
    safe.heaterPct = 0;
    hardwareApply(safe, alarm_, millis());
    if (!session.hasBatch()) {
        journal.checkpoint(session.saved());
        return;
    }
    LogRecord r;
    r.utc = clockUtc();
    r.activeSeconds = session.activeSeconds();
    r.phase = session.phase();
    r.weightG = reading.weightG;
    r.insideC = reading.insideC;
    r.outsideC = reading.outsideC;
    r.insideRh = reading.insideRh;
    r.valid = session.environmentReady(millis()) && session.scaleReady(millis());
    r.heaterPct = loggedHeat;
    journal.append(r, session.saved());
    lastLogMs_ = millis();
}
void Application::persistTransition(Phase previous) {
    if (previous == session.phase())
        return;
    if (session.phase() == Phase::Fault || session.phase() == Phase::TargetReached) {
        alarm_ = true;
        alarmSinceMs_ = millis();
    }
    if (session.phase() == Phase::Drying || session.phase() == Phase::Finished ||
        session.phase() == Phase::Setup)
        alarm_ = false;
    record();
    lastPhase_ = session.phase();
}
CommandResult Application::dispatch(const Command &command) {
    const auto now = millis();
    CommandResult result;
    if (hasAction_ && static_cast<std::uint32_t>(now - lastActionMs_) < 300) {
        result.message = "Please wait before sending another action.";
        return result;
    }
    hasAction_ = true;
    lastActionMs_ = now;
    session.update(reading, now);
    hardwareApply(session.demand(), alarm_, now);
    const auto previous = session.phase();
    result = execute(session, scale, command, now);
    if (result.accepted && command.action == Action::Silence)
        silence();
    // Apply the new safe demand BEFORE flash/EEPROM operations or responses.
    hardwareApply(session.demand(), alarm_, millis());
    if (result.accepted) {
        Demand safe = session.demand();
        safe.heaterPct = 0;
        hardwareApply(safe, alarm_, millis());
        if (result.calibrationChanged && !saveCalibration(scale))
            result.message = "Scale updated in RAM, but calibration flash save failed. Do not rely "
                             "on it after reboot.";
        if (result.newBatch) {
            journal.clear(session.saved());
            lastPhase_ = session.phase();
            alarm_ = false;
        } else if (session.phase() != previous)
            persistTransition(previous);
        else if (!result.calibrationChanged && command.action != Action::Silence)
            journal.checkpoint(session.saved());
    }
    std::snprintf(notice_, sizeof(notice_), "%s",
                  result.accepted ? "Action accepted" : "Rejected: check state/sensors/door");
    noticeUntilMs_ = millis() + 4000;
    return result;
}
void Application::serviceSerial() {
#if !(AGRIDRY_FULL_HARDWARE && defined(ARDUINO_ARCH_ESP8266))
    for (unsigned work = 0; work < 32 && Serial.available() > 0; ++work) {
        const char ch = static_cast<char>(Serial.read());
        if (ch == '\r')
            continue;
        if (ch != '\n') {
            if (ch < 32 || ch > 126 || serialLength_ + 1 >= sizeof(serial_))
                serialOverflow_ = true;
            else if (!serialOverflow_)
                serial_[serialLength_++] = ch;
            continue;
        }
        if (!serialOverflow_ && serialLength_) {
            serial_[serialLength_] = '\0';
            char *state = nullptr;
            char *name = strtok_r(serial_, " ", &state);
            if (name && std::strcmp(name, "status") == 0) {
                static char line[2400];
                if (formatStatus(line, sizeof(line), session, context()))
                    Serial.println(line);
            } else {
                Command command;
                bool valid = actionFromName(name, command.action);
                unsigned required = command.action == Action::Configure
                                        ? 3
                                        : (command.action == Action::Continue ||
                                                   command.action == Action::Calibrate ||
                                                   command.action == Action::Temperature
                                               ? 1
                                               : 0);
                float *args[] = {&command.first, &command.second, &command.third};
                for (unsigned i = 0; i < required; ++i)
                    valid = parseFiniteNumber(strtok_r(nullptr, " ", &state), *args[i]) && valid;
                if (strtok_r(nullptr, " ", &state))
                    valid = false;
                if (valid) {
                    const auto r = dispatch(command);
                    Serial.println(r.accepted ? F("{\"accepted\":true}")
                                              : F("{\"accepted\":false}"));
                } else
                    Serial.println(F("{\"error\":\"invalid_command\"}"));
            }
        } else if (serialOverflow_)
            Serial.println(F("{\"error\":\"command_too_long_or_malformed\"}"));
        serialLength_ = 0;
        serialOverflow_ = false;
    }
#endif
}

void Application::serviceKeypad(std::uint32_t now) {
    const char key = keypadPoll(now);
    if (!key)
        return;
    silence();
    Command command;
    bool send = false;
    if (entry_ != Entry::None) {
        if (key == 'C') {
            entry_ = Entry::None;
            inputLength_ = 0;
            return;
        }
        if (key == '#') {
            float value = 0;
            bool valid = true;
            if (entry_ != Entry::ConfirmTare && entry_ != Entry::ConfirmNewBatch)
                valid = parseFiniteNumber(input_, value);
            switch (entry_) {
            case Entry::InitialMoisture:
                command.action = Action::Configure;
                command.first = value;
                command.second = session.recipe().finalMoisturePct;
                command.third = session.recipe().setpointC;
                break;
            case Entry::FinalMoisture:
                command.action = Action::Configure;
                command.first = session.recipe().initialMoisturePct;
                command.second = value;
                command.third = session.recipe().setpointC;
                break;
            case Entry::Temperature:
                command.action = Action::Temperature;
                command.first = value;
                break;
            case Entry::ReferenceMass:
                command.action = Action::Calibrate;
                command.first = value;
                break;
            case Entry::Continue:
                command.action = Action::Continue;
                command.first = value;
                break;
            case Entry::ConfirmTare:
                command.action = Action::Tare;
                break;
            case Entry::ConfirmNewBatch:
                command.action = Action::NewBatch;
                break;
            default:
                valid = false;
                break;
            }
            if (valid)
                dispatch(command);
            entry_ = Entry::None;
            inputLength_ = 0;
            input_[0] = '\0';
            return;
        }
        if (key == 'D' && inputLength_)
            input_[--inputLength_] = '\0';
        if ((key >= '0' && key <= '9') || (key == '*' && !std::strchr(input_, '.'))) {
            if (inputLength_ + 1 < sizeof(input_)) {
                input_[inputLength_++] = key == '*' ? '.' : key;
                input_[inputLength_] = '\0';
            }
        }
        return;
    }
    inputLength_ = 0;
    input_[0] = '\0';
    if (session.phase() == Phase::Fault && key == '#') {
        command.action = Action::ResetFault;
        send = true;
    } else if (session.phase() == Phase::Setup) {
        if (key == 'A')
            entry_ = Entry::InitialMoisture;
        if (key == 'B')
            entry_ = Entry::FinalMoisture;
        if (key == 'C')
            entry_ = Entry::Temperature;
        if (key == '*')
            entry_ = Entry::ConfirmTare;
        if (key == '#')
            entry_ = Entry::ReferenceMass;
        if (key == 'D') {
            command.action = Action::Start;
            send = true;
        }
    } else if (session.phase() == Phase::Drying || session.phase() == Phase::Paused) {
        if (key == 'A') {
            command.action = session.phase() == Phase::Drying ? Action::Pause : Action::Resume;
            send = true;
        }
        if (key == 'C')
            entry_ = Entry::Temperature;
        if (key == 'D') {
            if (finishArmed_ && static_cast<std::uint32_t>(now - finishArmedMs_) <= 5000) {
                command.action = Action::Finish;
                send = true;
                finishArmed_ = false;
            } else {
                finishArmed_ = true;
                finishArmedMs_ = now;
                std::snprintf(notice_, sizeof(notice_), "D again within 5s = FINISH");
                noticeUntilMs_ = now + 5000;
            }
        }
    } else if (session.phase() == Phase::TargetReached) {
        if (key == 'A')
            entry_ = Entry::Continue;
        if (key == 'B') {
            command.action = Action::Finish;
            send = true;
        }
    } else if (session.phase() == Phase::Finished && key == 'D')
        entry_ = Entry::ConfirmNewBatch;
    if (send)
        dispatch(command);
}

void Application::serviceSafety() {
    auto now = millis();
    // Never replace stale samples before checking them, even after a slow web/TFT operation.
    session.update(reading, now);
    hardwareApply(session.demand(), alarm_, now);
    hardwarePoll(reading, scale, session, now);
    now = millis();
    session.update(reading, now);
    hardwareApply(session.demand(), alarm_, now);
}

void Application::tick() {
    serviceSafety();
    auto now = millis();
    persistTransition(lastPhase_);
    networkPoll();
    serviceSerial();
    serviceKeypad(millis());
    now = millis();
    session.update(reading, now);
    hardwareApply(session.demand(), alarm_, now);
    persistTransition(lastPhase_);
    clockPoll(now, networkConnected());
    if (session.phase() == Phase::Drying &&
        static_cast<std::uint32_t>(now - lastLogMs_) >= journal.intervalSeconds() * 1000UL)
        record();
    if (alarm_ && static_cast<std::uint32_t>(now - alarmSinceMs_) >= 600000)
        silence();
    char prompt[45] = {};
    if (entry_ != Entry::None) {
        const char *labels[] = {"",
                                "IM%",
                                "Final%",
                                "Temp C",
                                "Reference grams",
                                "Lower final%",
                                "EMPTY scale: # TARE",
                                "Download CSV first: # NEW"};
        std::snprintf(prompt, sizeof(prompt), "%s %s #OK C:ESC",
                      labels[static_cast<unsigned>(entry_)], input_);
    } else if (static_cast<std::int32_t>(noticeUntilMs_ - now) > 0)
        std::snprintf(prompt, sizeof(prompt), "%s", notice_);
    displayUpdate(session, context(), prompt, now);
    if (static_cast<std::uint32_t>(now - lastStatusMs_) >= 5000) {
        lastStatusMs_ = now;
        static char line[2400];
        if (formatStatus(line, sizeof(line), session, context()))
            Serial.println(line);
    }
    delay(1);
}
} // namespace full
} // namespace agridry
#endif
