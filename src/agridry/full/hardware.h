#pragma once
#include "device.h"
#include <cstddef>

namespace agridry {
namespace full {
void hardwareBegin(ScaleFilter &scale, Journal &journal);
void hardwarePoll(Reading &reading, ScaleFilter &scale, const Session &session,
                  std::uint32_t nowMs);
void hardwareApply(const Demand &demand, bool alarm, std::uint32_t nowMs);
void hardwareContext(StatusContext &context);
bool saveCalibration(const ScaleFilter &scale);
void displayUpdate(const Session &session, const StatusContext &context, const char *prompt,
                   std::uint32_t nowMs);
char keypadPoll(std::uint32_t nowMs);
std::uint32_t clockUtc();
bool setClockUtc(std::uint32_t utc);
void clockPoll(std::uint32_t nowMs, bool wifiConnected);
void networkBegin();
void networkPoll();
void networkContext(StatusContext &context);
bool networkConnected();
void networkAddress(char *output, std::size_t capacity);
} // namespace full
} // namespace agridry
