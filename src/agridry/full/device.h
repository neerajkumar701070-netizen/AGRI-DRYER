#pragma once
#include "commands.h"
#include "journal.h"
#include "status.h"

namespace agridry {
namespace full {
class Application {
  public:
    Application();
    void begin();
    void tick();
    void serviceSafety();
    CommandResult dispatch(const Command &command);
    StatusContext context() const;
    void record();
    void silence();
    Session session;
    ScaleFilter scale;
    Journal journal;
    Reading reading;

  private:
    void serviceSerial();
    void serviceKeypad(std::uint32_t nowMs);
    void persistTransition(Phase previous);
    Phase lastPhase_ = Phase::Setup;
    std::uint32_t lastLogMs_ = 0, lastStatusMs_ = 0, alarmSinceMs_ = 0, lastActionMs_ = 0;
    std::uint32_t finishArmedMs_ = 0;
    bool alarm_ = false, hasAction_ = false, finishArmed_ = false;
    char serial_[80] = {}, input_[16] = {}, notice_[45] = {};
    std::uint32_t noticeUntilMs_ = 0;
    unsigned int serialLength_ = 0, inputLength_ = 0;
    bool serialOverflow_ = false;
    enum class Entry {
        None,
        InitialMoisture,
        FinalMoisture,
        Temperature,
        ReferenceMass,
        Continue,
        ConfirmTare,
        ConfirmNewBatch
    } entry_ = Entry::None;
};
extern Application application;
} // namespace full
} // namespace agridry
