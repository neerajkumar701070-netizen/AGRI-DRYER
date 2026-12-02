#pragma once
#include "session.h"
#include "journal.h"
#include <cstddef>

namespace agridry {
namespace full {
struct StatusContext {
    enum class Profile { Simulated, Hardware, Desktop } profile = Profile::Simulated;
    enum class Network { Disabled, AccessPoint, Station, Desktop } network = Network::Disabled;
    std::uint32_t uptimeMs = 0, utc = 0;
    unsigned int records = 0, compactions = 0;
    std::uint32_t logIntervalSeconds = Journal::baseIntervalSeconds;
    bool outputsEnabled = false, heaterPermitted = false, storagePersistent = false,
         storageDamaged = false;
    bool primarySensorOk = false, backupSensorOk = false, alarm = false;
    float heaterAppliedPct = 0;
    bool fanApplied = false;
};
bool formatStatus(char *output, std::size_t capacity, const Session &session,
                  const StatusContext &context);
bool formatLogJson(char *output, std::size_t capacity, const LogRecord &record);
const char *csvHeader();
bool formatLogCsv(char *output, std::size_t capacity, const LogRecord &record,
                  const Session &session);
} // namespace full
} // namespace agridry
