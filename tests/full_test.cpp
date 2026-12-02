#include "session.h"
#include "scale.h"
#include "journal.h"
#include "commands.h"
#include "status.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>

using namespace agridry::full;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(std::string(__FILE__) + ":" + std::to_string(__LINE__) + ": " #x); } while (false)
namespace {
Reading reading(std::uint32_t now = 0, float grams = 1000) {
    Reading r; r.insideC = r.maximumObservedC = 35; r.insideRh = 70; r.outsideC = 28; r.outsideRh = 50;
    r.weightG = grams; r.environmentAtMs = r.weightAtMs = r.ioAtMs = now;
    r.environmentValid = r.scaleConnected = r.calibrated = r.stable = r.ioHealthy = r.doorClosed = r.airflowProven = true;
    return r;
}
void fresh(Session& s, std::uint32_t now, float weight = 1000) { s.update(reading(now, weight), now); }
void start(Session& s, std::uint32_t now = 0) { fresh(s, now); CHECK(s.start(now)); }

void triangle_and_config_validation() {
    Session s; start(s);
    CHECK(std::fabs(s.dryMatterG() - 450) < .01f); CHECK(std::fabs(s.targetWeightG() - 505.618f) < .01f);
    CHECK(std::fabs(s.estimatedMoisturePct() - 55) < .01f);
    Recipe bad; bad.initialMoisturePct = NAN; Session idle; CHECK(!idle.configure(bad));
    bad = Recipe(); bad.finalMoisturePct = bad.initialMoisturePct; CHECK(!idle.configure(bad));
    CHECK(!s.configure(Recipe())); CHECK(!s.setTemperature(INFINITY)); CHECK(!s.setTemperature(55)); CHECK(s.setTemperature(41));
}
void start_requires_all_interlocks() {
    for (unsigned field = 0; field < 9; ++field) {
        Session s; Reading r = reading();
        switch (field) {
        case 0: r.stable = false; break; case 1: r.calibrated = false; break; case 2: r.scaleConnected = false; break;
        case 3: r.environmentValid = false; break; case 4: r.doorClosed = false; break; case 5: r.ioHealthy = false; break;
        case 6: r.weightG = 49; break; case 7: r.overload = true; break; case 8: r.weightG = NAN; break;
        }
        s.update(r, 0); CHECK(!s.start(0)); CHECK(s.demand().heaterPct == 0);
    }
}
void pi_and_ventilation() {
    Session s; start(s); CHECK(s.demand().heaterPct == 100);
    auto r = reading(100, 999); r.insideC = r.maximumObservedC = 43; s.update(r, 100);
    CHECK(s.demand().heaterPct == 0 && s.demand().fan);
    r = reading(200, 999); r.insideRh = 90; s.update(r, 200); CHECK(s.demand().fan);
    r = reading(300, 999); r.insideRh = 70; s.update(r, 300); CHECK(!s.demand().fan);
}
void door_open_pauses_and_never_auto_resumes() {
    Session s; start(s); auto r = reading(100); r.doorClosed = false; s.update(r, 100);
    CHECK(s.phase() == Phase::Paused); CHECK(s.demand().heaterPct == 0 && !s.demand().fan);
    CHECK(std::strcmp(s.pauseReason(), "door_open") == 0); fresh(s, 200); CHECK(s.phase() == Phase::Paused);
    CHECK(s.resume(200)); CHECK(s.phase() == Phase::Drying);
}
void target_requires_continuous_full_minute() {
    Session s; start(s); fresh(s, 1000, 505); CHECK(s.targetConfirming());
    fresh(s, 60000, 505); CHECK(s.phase() == Phase::Drying);
    fresh(s, 61000, 505); CHECK(s.phase() == Phase::TargetReached); CHECK(s.demand().heaterPct == 0);
}
void unstable_samples_break_confirmation() {
    Session s; start(s); fresh(s, 1000, 505);
    auto r = reading(30000, 505); r.stable = false; s.update(r, 30000); CHECK(!s.targetConfirming());
    fresh(s, 31000, 505); fresh(s, 90000, 505); CHECK(s.phase() == Phase::Drying);
    fresh(s, 91000, 505); CHECK(s.phase() == Phase::TargetReached);
}
void pause_and_above_target_break_confirmation() {
    Session s; start(s); fresh(s, 1000, 505); fresh(s, 2000, 506); CHECK(!s.targetConfirming());
    fresh(s, 3000, 505); CHECK(s.pause(3000)); CHECK(!s.targetConfirming());
    fresh(s, 100000, 505); CHECK(s.phase() == Phase::Paused); CHECK(s.resume(100000));
    fresh(s, 100001, 505); fresh(s, 160000, 505); CHECK(s.phase() == Phase::Drying);
    fresh(s, 160001, 505); CHECK(s.phase() == Phase::TargetReached);
}
void continue_finish_and_new_batch() {
    Session s; start(s); fresh(s, 1000, 505); fresh(s, 61000, 505);
    CHECK(!s.continueTo(11, 61000)); CHECK(!s.continueTo(NAN, 61000)); CHECK(s.continueTo(10, 61000));
    CHECK(std::fabs(s.targetWeightG() - 500) < .01f); CHECK(s.phase() == Phase::Drying);
    CHECK(!s.newBatch()); CHECK(s.finish(61000)); CHECK(s.phase() == Phase::Finished);
    CHECK(s.progressPct() < 100); // Operator FINISH must not fabricate successful completion.
    CHECK(s.newBatch()); CHECK(s.phase() == Phase::Setup); CHECK(!s.hasBatch()); CHECK(std::isnan(s.targetWeightG()));
}
void mass_loss_assumptions_are_not_clamped_to_false_moisture() {
    Session s; start(s); fresh(s, 100, 440); CHECK(s.problem() == Problem::LoadChanged);
    CHECK(std::isnan(s.estimatedMoisturePct())); CHECK(s.demand().heaterPct == 0);
    Session added; start(added); fresh(added, 100, 1250); CHECK(added.problem() == Problem::LoadChanged);
}
void invalid_stale_overload_and_io_faults() {
    struct Case { Problem problem; unsigned field; };
    const Case cases[] = {{Problem::Environment,0},{Problem::StaleEnvironment,1},{Problem::Scale,2},
        {Problem::StaleScale,3},{Problem::Io,4},{Problem::Overload,5},{Problem::Environment,6}};
    for (const auto& c : cases) {
        Session s; start(s); auto r = reading(20000);
        switch (c.field) {
        case 0:r.insideC=NAN;break; case 1:r.environmentAtMs=0;break; case 2:r.scaleConnected=false;break;
        case 3:r.weightAtMs=0;break; case 4:r.ioAtMs=0;break; case 5:r.overload=true;break; case 6:r.outsideRh=101;break;
        }
        s.update(r,20000); CHECK(s.problem()==c.problem); CHECK(s.phase()==Phase::Fault); CHECK(s.demand().heaterPct==0);
    }
}
void redundant_hot_reading_trips_and_reset_is_safe() {
    Session s; start(s); auto r=reading(100); r.maximumObservedC=60; s.update(r,100);
    CHECK(s.problem()==Problem::OverTemperature); CHECK(!s.resetFault(100));
    r=reading(200); r.insideC=r.maximumObservedC=54; s.update(r,200); CHECK(!s.resetFault(200));
    fresh(s,300); CHECK(s.phase()==Phase::Fault); CHECK(s.resetFault(300)); CHECK(s.phase()==Phase::Paused);
    CHECK(s.demand().heaterPct==0); CHECK(s.resume(300));
}
void first_fault_latched_and_missing_airflow_inhibits_heat() {
    Limits l; l.monitorPhysicalHeating=true; Session s(l); start(s);
    auto r=reading(100); r.airflowProven=false; s.update(r,100); CHECK(s.problem()==Problem::Airflow);
    r=reading(200); r.insideC=r.maximumObservedC=60; s.update(r,200); CHECK(s.problem()==Problem::Airflow);
    CHECK(!s.resetFault(200)); fresh(s,300); CHECK(s.resetFault(300)); CHECK(s.phase()==Phase::Paused);
}
void no_temperature_rise_requires_actual_heater_permission() {
    Limits l; l.noRiseTimeoutMs=1000; l.monitorPhysicalHeating=true; Session s(l); start(s);
    fresh(s,999); CHECK(s.phase()==Phase::Drying); fresh(s,1000); CHECK(s.problem()==Problem::NoTemperatureRise);
    l.monitorPhysicalHeating=false; Session simulated(l); start(simulated); fresh(simulated,2000); CHECK(simulated.phase()==Phase::Drying);
}
void run_timeout_is_not_target_reached() {
    Limits l; l.maximumRunMs=5000; Session s(l); start(s); fresh(s,5000); CHECK(s.problem()==Problem::RunTimeout);
    CHECK(s.phase()==Phase::Fault && s.phase()!=Phase::TargetReached);
}
void rollover_and_paused_elapsed() {
    Session s; const std::uint32_t startAt=0xfffffff0UL; start(s,startAt); fresh(s,startAt+1000U); CHECK(s.activeSeconds()==1);
    CHECK(s.pause(startAt+1000U)); fresh(s,startAt+5000U); CHECK(s.activeSeconds()==1); CHECK(s.resume(startAt+5000U));
    fresh(s,startAt+6000U); CHECK(s.activeSeconds()==2);
}
void power_restore_never_heats_or_fabricates_samples() {
    Session before; start(before); fresh(before,1000,900); auto saved=before.saved();
    Session after; CHECK(after.restore(saved,0)); CHECK(after.phase()==Phase::Paused);
    after.update(Reading(),100); CHECK(after.phase()==Phase::Paused && after.demand().heaterPct==0);
    CHECK(!after.resume(100)); fresh(after,200,900); CHECK(after.phase()==Phase::Paused); CHECK(after.resume(200));
    saved.startWeightG=NAN; CHECK(!after.restore(saved,300));
}
void numeric_parser_rejects_nan_infinity_and_garbage() {
    float value=0; CHECK(parseFiniteNumber("45.5",value)); CHECK(value==45.5f);
    const char* bad[]={"","nan","NaN","inf","-inf","1e999","45oops","1 2",nullptr};
    for (const char* text:bad) CHECK(!parseFiniteNumber(text,value));
}
void scale_tare_calibrate_negative_factor_and_stability() {
    ScaleFilter scale;
    for (unsigned i=0;i<8;++i) scale.push(1000,i*100);
    CHECK(!scale.calibration().calibrated); CHECK(scale.tare(700));
    for (unsigned i=0;i<8;++i) scale.push(-99000,800+i*100);
    CHECK(scale.calibrate(1000,1500)); CHECK(scale.calibration().countsPerGram==-100);
    for (unsigned i=0;i<40;++i) scale.push(-99000,1600+i*100);
    CHECK(std::fabs(scale.grams()-1000)<.01f); CHECK(scale.stable(5500));
    scale.tick(7501); CHECK(!scale.connected(7501)); CHECK(!scale.stable(7501));
}
void scale_rejects_unstable_saturated_and_invalid_calibration() {
    ScaleFilter scale; Calibration c; c.calibrated=c.tared=true; c.countsPerGram=100; CHECK(scale.restore(c));
    for (unsigned i=0;i<40;++i) scale.push(i%2 ? 100000 : 110000,i*100);
    CHECK(!scale.stable(3900)); scale.push(8388607,4000); CHECK(scale.overload()); CHECK(std::isnan(scale.grams()));
    c.countsPerGram=NAN; CHECK(!scale.restore(c)); c.countsPerGram=0; CHECK(!scale.restore(c));
    CHECK(!scale.calibrate(NAN,4000)); CHECK(!scale.calibrate(0,4000));
}
void scale_commands_cannot_change_an_active_batch() {
    Session s; start(s); ScaleFilter scale; Journal journal; (void)journal;
    Command c; c.action=Action::Tare; CHECK(!execute(s,scale,c,0).accepted);
    c.action=Action::Calibrate; c.first=1000; CHECK(!execute(s,scale,c,0).accepted);
    Action action; CHECK(!actionFromName("random",action)); CHECK(actionFromName("reset_fault",action)); CHECK(action==Action::ResetFault);
}
struct Memory {
    std::array<std::uint8_t,4096> bytes;
    int remaining=-1;
    Memory() { bytes.fill(0xff); }
    static bool read(void* p,std::uint16_t address,std::uint8_t* out,std::size_t n) {
        auto& m=*static_cast<Memory*>(p); if(address>m.bytes.size() || n>m.bytes.size()-address) return false;
        std::memcpy(out,m.bytes.data()+address,n); return true;
    }
    static bool write(void* p,std::uint16_t address,const std::uint8_t* in,std::size_t n) {
        auto& m=*static_cast<Memory*>(p); if(address>m.bytes.size() || n>m.bytes.size()-address) return false;
        for(std::size_t i=0;i<n;++i) { if(m.remaining==0) return false; m.bytes[address+i]=in[i]; if(m.remaining>0)--m.remaining; }
        return true;
    }
    StorageIO io() { StorageIO s; s.context=this; s.read=read; s.write=write; return s; }
};
LogRecord record(unsigned value=0) { LogRecord r; r.weightG=1000-static_cast<float>(value); r.insideC=40.25f; r.outsideC=28.5f; r.insideRh=70; r.heaterPct=0; r.phase=Phase::Drying; r.activeSeconds=value; r.valid=true; return r; }
void crc_calibration_roundtrip_and_corruption() {
    const char* sample="123456789"; CHECK(crc32(reinterpret_cast<const std::uint8_t*>(sample),9)==0xcbf43926UL);
    std::uint8_t bytes[24]; encodeCalibration(bytes,sizeof(bytes),-100,1234,true,true);
    float f; std::int32_t offset; bool calibrated,tared;
    CHECK(decodeCalibration(bytes,sizeof(bytes),f,offset,calibrated,tared)); CHECK(f==-100 && offset==1234 && calibrated && tared);
    bytes[5]^=0x80; CHECK(!decodeCalibration(bytes,sizeof(bytes),f,offset,calibrated,tared));
}
void journal_roundtrip_ring_and_session_restore() {
    Memory m; Journal journal; CHECK(!journal.begin(m.io())); CHECK(journal.persistent());
    Session s; start(s);
    for(unsigned i=0;i<140;++i) CHECK(journal.append(record(i),s.saved()));
    CHECK(journal.count()==128); LogRecord oldest; CHECK(journal.get(0,oldest)); CHECK(oldest.activeSeconds==12);
    Journal restored; CHECK(restored.begin(m.io())); CHECK(restored.count()==128); CHECK(!restored.damagedRecords());
    CHECK(restored.get(127,oldest)); CHECK(oldest.activeSeconds==139); CHECK(std::fabs(oldest.insideC-40.25f)<.01f);
    Session recovered; CHECK(recovered.restore(restored.session(),0)); CHECK(recovered.phase()==Phase::Paused);
}
void journal_torn_header_falls_back_without_auto_resuming() {
    Memory m; Journal journal; journal.begin(m.io()); Session s; start(s);
    CHECK(journal.append(record(1),s.saved())); m.remaining=Journal::recordSize+12;
    CHECK(!journal.append(record(2),s.saved())); CHECK(!journal.persistent()); m.remaining=-1;
    Journal restored; CHECK(restored.begin(m.io())); CHECK(restored.count()==1); LogRecord r; CHECK(restored.get(0,r)); CHECK(r.activeSeconds==1);
}
void journal_corruption_is_reported_not_silently_trusted() {
    Memory m; Journal journal; journal.begin(m.io()); Session s; start(s); CHECK(journal.append(record(),s.saved()));
    m.bytes[2*Journal::headerSize+12]^=0x80;
    Journal restored; CHECK(restored.begin(m.io())); CHECK(restored.damagedRecords()); LogRecord r; CHECK(!restored.get(0,r));
    CHECK(restored.clear(SavedSession())); CHECK(restored.count()==0);
}
void journal_ram_fallback_still_logs() {
    Journal journal; CHECK(!journal.begin(StorageIO())); CHECK(!journal.persistent());
    Session s; start(s); CHECK(!journal.append(record(),s.saved())); CHECK(journal.count()==1); LogRecord r; CHECK(journal.get(0,r));
}
void full_status_and_csv_are_bounded_and_honest() {
    Session s; start(s); StatusContext context; context.profile=StatusContext::Profile::Desktop;
    char json[2400]; CHECK(formatStatus(json,sizeof(json),s,context));
    const std::string text(json); CHECK(text.find("\"estimate_only\":true")!=std::string::npos);
    CHECK(text.find("\"heater_applied_pct\":0.00")!=std::string::npos); CHECK(text.find("\"utc\":null")!=std::string::npos);
    char tiny[8]; CHECK(!formatStatus(tiny,sizeof(tiny),s,context)); CHECK(tiny[0]=='\0');
    CHECK(!formatStatus(nullptr,0,s,context));
    char row[280]; CHECK(formatLogJson(row,sizeof(row),record())); CHECK(std::strstr(row,"null"));
    CHECK(formatLogCsv(row,sizeof(row),record(),s)); CHECK(std::strstr(csvHeader(),"estimated_moisture_pct"));
}
}
int main() {
    struct Test { const char* name; void(*run)(); };
#define TEST(x) {#x,x}
    const Test tests[]={TEST(triangle_and_config_validation),TEST(start_requires_all_interlocks),TEST(pi_and_ventilation),
      TEST(door_open_pauses_and_never_auto_resumes),TEST(target_requires_continuous_full_minute),TEST(unstable_samples_break_confirmation),
      TEST(pause_and_above_target_break_confirmation),TEST(continue_finish_and_new_batch),TEST(mass_loss_assumptions_are_not_clamped_to_false_moisture),
      TEST(invalid_stale_overload_and_io_faults),TEST(redundant_hot_reading_trips_and_reset_is_safe),TEST(first_fault_latched_and_missing_airflow_inhibits_heat),
      TEST(no_temperature_rise_requires_actual_heater_permission),TEST(run_timeout_is_not_target_reached),TEST(rollover_and_paused_elapsed),
      TEST(power_restore_never_heats_or_fabricates_samples),TEST(numeric_parser_rejects_nan_infinity_and_garbage),
      TEST(scale_tare_calibrate_negative_factor_and_stability),TEST(scale_rejects_unstable_saturated_and_invalid_calibration),
      TEST(scale_commands_cannot_change_an_active_batch),TEST(crc_calibration_roundtrip_and_corruption),
      TEST(journal_roundtrip_ring_and_session_restore),TEST(journal_torn_header_falls_back_without_auto_resuming),
      TEST(journal_corruption_is_reported_not_silently_trusted),TEST(journal_ram_fallback_still_logs),TEST(full_status_and_csv_are_bounded_and_honest)};
    unsigned count=0;
    for(const auto& test:tests) { try { test.run(); std::printf("PASS %s\n",test.name); ++count; } catch(const std::exception& e) { std::fprintf(stderr,"FAIL %s: %s\n",test.name,e.what()); return 1; } }
    std::printf("%u full-feature core tests passed.\n",count); return 0;
}
