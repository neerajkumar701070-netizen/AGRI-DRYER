#pragma once
#include "session.h"
#include "scale.h"

namespace agridry {
namespace full {
enum class Action {
    Start,
    Pause,
    Resume,
    Finish,
    NewBatch,
    Continue,
    Configure,
    Temperature,
    Tare,
    Calibrate,
    ResetFault,
    Silence
};
struct Command {
    Action action = Action::Start;
    float first = 0, second = 0, third = 0;
};
struct CommandResult {
    bool accepted = false;
    bool calibrationChanged = false;
    bool newBatch = false;
    const char *message = "Action rejected: check state, fresh sensors, door, scale and limits.";
};
bool actionFromName(const char *name, Action &action);
CommandResult execute(Session &session, ScaleFilter &scale, const Command &command,
                      std::uint32_t nowMs);
} // namespace full
} // namespace agridry
