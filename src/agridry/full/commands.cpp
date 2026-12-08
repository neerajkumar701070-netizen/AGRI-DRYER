#include "commands.h"
#include <cstring>

namespace agridry {
namespace full {
bool actionFromName(const char *name, Action &action) {
    if (!name)
        return false;
    const char *names[] = {"start",     "pause",     "resume",      "finish",
                           "new_batch", "continue",  "configure",   "temperature",
                           "tare",      "calibrate", "reset_fault", "silence"};
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        if (std::strcmp(name, names[i]) == 0) {
            action = static_cast<Action>(i);
            return true;
        }
    }
    return false;
}
CommandResult execute(Session &s, ScaleFilter &scale, const Command &c, std::uint32_t now) {
    CommandResult r;
    switch (c.action) {
    case Action::Start:
        r.accepted = s.start(now);
        break;
    case Action::Pause:
        r.accepted = s.pause(now);
        break;
    case Action::Resume:
        r.accepted = s.resume(now);
        break;
    case Action::Finish:
        r.accepted = s.finish(now);
        break;
    case Action::NewBatch:
        r.accepted = s.newBatch();
        r.newBatch = r.accepted;
        break;
    case Action::Continue:
        r.accepted = s.continueTo(c.first, now);
        break;
    case Action::Configure: {
        Recipe recipe;
        recipe.initialMoisturePct = c.first;
        recipe.finalMoisturePct = c.second;
        recipe.setpointC = c.third;
        r.accepted = s.configure(recipe);
        break;
    }
    case Action::Temperature:
        r.accepted = s.setTemperature(c.first);
        break;
    case Action::Tare:
        r.accepted = s.scaleEditable() && scale.tare(now);
        r.calibrationChanged = r.accepted;
        break;
    case Action::Calibrate:
        r.accepted = s.scaleEditable() && scale.calibrate(c.first, now);
        r.calibrationChanged = r.accepted;
        break;
    case Action::ResetFault:
        r.accepted = s.resetFault(now);
        break;
    case Action::Silence:
        r.accepted = true;
        break;
    }
    if (r.accepted)
        r.message = "Action accepted. Check the updated session state.";
    return r;
}
} // namespace full
} // namespace agridry
