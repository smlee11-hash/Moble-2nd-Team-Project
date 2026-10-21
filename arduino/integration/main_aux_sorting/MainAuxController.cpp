#include "MainAuxController.h"
#include "Settings.h"
#include <Arduino.h>
#include <Servo.h>
#include <avr/pgmspace.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

// Include the maintained originals, rather than copy/rename their algorithms.
// Their namespaced setup/loop are helpers, NOT Arduino entry points.
namespace MainCore {
#include "../../bench/main_sorting_test/main_sorting_test.ino"
}
#undef LOG
namespace AuxCore {
#include "../../../sorting/bench/aux_sensorless_main_bridge_D11/aux_sensorless_main_bridge_D11.ino"
}
#undef LOG
#define LINK_LOG(format, ...) MainCore::queueLog_P(PSTR(format), ##__VA_ARGS__)

static_assert(MainCore::MAIN_IA == 2 && MainCore::MAIN_IB == 3 &&
              AuxCore::AUX_IA == 5 && AuxCore::AUX_IB == 6 && AUX_GUIDE_PIN == 11,
              "Review wiring assumptions before changing original pins");
static_assert(MainCore::SERVO_PINS[0] == 12 && MainCore::SERVO_PINS[1] == 13,
              "Review main servo allocation");

namespace MainAux {
// These are MAIN-owned substates of WAIT_AUX_READY/TRANSFER_AUX/WAIT_CLEAR.
// AuxCore only manages its own device sequence; it never releases the next item.
enum Origin : uint8_t { TOP_ORIGIN, SIDE_ORIGIN, UNKNOWN_ORIGIN };
enum Phase : uint8_t { NONE, NEED_SETTINGS, PREPARING, WAIT_OUTPUT, TRANSFERRING,
                       WAIT_MOTOR_DONE, WAIT_EMPTY, EMPTY_CONFIRMED, ABORTED };
struct Handoff {
  Phase phase;
  Origin origin;
  MainCore::Route route;
  AuxCore::AuxRoute destination;
  uint32_t passage, duration;
  char session[17];
  uint8_t missing;
};
Handoff handoff = {};
Origin lastOrigin = UNKNOWN_ORIGIN;
uint32_t transferMs[2] = {MainAuxSettings::TRANSFER_TOP_MS, MainAuxSettings::TRANSFER_SIDE_MS};
int8_t mapping[3] = {MainAuxSettings::LABEL_DESTINATION, MainAuxSettings::PIN_DESTINATION,
                    MainAuxSettings::LENS_DESTINATION};
int8_t txOwner = -1;
bool preferAux = false;

const char *phaseName() {
  switch (handoff.phase) {
    case NONE: return "NONE"; case NEED_SETTINGS: return "NEED_SETTINGS";
    case PREPARING: return "PREPARING"; case WAIT_OUTPUT: return "WAIT_AUX_OUTPUT";
    case TRANSFERRING: return "TRANSFERRING"; case WAIT_MOTOR_DONE: return "WAIT_AUX_MOTOR_DONE";
    case WAIT_EMPTY: return "WAIT_OPERATOR_EMPTY"; case EMPTY_CONFIRMED: return "EMPTY_CONFIRMED";
    default: return "ABORTED";
  }
}
const char *originName(Origin o) { return o == TOP_ORIGIN ? "TOP" : o == SIDE_ORIGIN ? "SIDE" : "UNKNOWN"; }
bool active() { return handoff.phase >= NEED_SETTINGS && handoff.phase <= WAIT_EMPTY; }
bool allOutputsOff() {
  return !MainCore::motorOutput && AuxCore::beltIdle() && !AuxCore::guide.moving &&
         !MainCore::axes[0].moving && !MainCore::axes[1].moving;
}
void rememberOrigin() {
  if (MainCore::state == MainCore::WAIT_TOP_RESULT) lastOrigin = TOP_ORIGIN;
  if (MainCore::state == MainCore::WAIT_SIDE_RESULT) lastOrigin = SIDE_ORIGIN;
}
void cancelAux(bool release = false) {
  AuxCore::mainAuxEmergencyCancel();
  if (release) AuxCore::stopAll(true);
  handoff.phase = ABORTED;
}
void haltAll(bool fault, const char *reason, bool release = false) {
  // STOP is not a recovery command for an existing FAULT.
  MainCore::halt(fault || MainCore::state == MainCore::FAULT, reason, release);
  cancelAux(release);
}
void afterCore(MainCore::State before) {
  if ((MainCore::state == MainCore::FAULT || MainCore::state == MainCore::STOPPED) &&
      MainCore::state != before) cancelAux();
}
int8_t destinationFor(MainCore::Route route) {
  if (route == MainCore::HOLD_ROUTE) return AuxCore::AUX_HOLD;
  if (route == MainCore::LABEL_ROUTE) return mapping[0];
  if (route == MainCore::PIN_ROUTE) return mapping[1];
  if (route == MainCore::LENS_ROUTE) return mapping[2];
  return -1;
}
const char *auxFailure(AuxCore::AuxApiPhase previous) {
  if (previous == AuxCore::API_PREPARING) return "AUX_GUIDE_PREPARE_FAILED";
  if (previous == AuxCore::API_SETTLING) return "AUX_SETTLE_FAILED";
  if (previous == AuxCore::API_WAIT_OUTPUT) return "AUX_OUTPUT_START_FAILED";
  if (previous == AuxCore::API_RUNNING) return "AUX_OUTPUT_INTERRUPTED";
  return "AUX_CANCELLED_OR_STATE_MISMATCH";
}
void service() {
  rememberOrigin();
  const MainCore::State before = MainCore::state;
  MainCore::serviceControl();
  if (MainCore::state == MainCore::IDLE || MainCore::benchEditable()) MainCore::serviceAxes();
  afterCore(before);
  rememberOrigin();
  // The original main waits in WAIT_CLEAR after its transfer has finished.
  // Keep the whole-product guards active while AUX still owns that product.
  if ((active() || handoff.phase == EMPTY_CONFIRMED) && MainCore::state == MainCore::WAIT_CLEAR) {
    if (MainCore::sensors[0].sequence != MainCore::topConsumed) {
      haltAll(true, "UNEXPECTED_TOP_REENTRY_DURING_AUX"); return;
    }
    if (MainCore::liveMode && (!MainCore::heartbeatSeen ||
        MainCore::elapsedMs(millis(), MainCore::lastHeartbeat) >= MainCore::LIVE_HEARTBEAT_MS)) {
      haltAll(true, "PC_HEARTBEAT_TIMEOUT"); return;
    }
  }
  const AuxCore::AuxApiPhase oldAux = AuxCore::auxApi.phase;
  AuxCore::auxUpdate();
  if (handoff.phase == NONE && !AuxCore::auxIsReady() &&
      MainCore::state != MainCore::STOPPED && MainCore::state != MainCore::FAULT) {
    haltAll(true, "AUX_UNEXPECTED_STATE_WITHOUT_MAIN_REQUEST"); return;
  }
  if (active() && AuxCore::auxApi.phase == AuxCore::API_CANCELLED) {
    haltAll(true, auxFailure(oldAux)); return;
  }
  if (active()) {
    const AuxCore::AuxApiPhase p = AuxCore::auxApi.phase;
    const bool matching =
      (handoff.phase == NEED_SETTINGS && AuxCore::auxIsReady()) ||
      (handoff.phase == PREPARING && (p == AuxCore::API_PREPARING || p == AuxCore::API_SETTLING || p == AuxCore::API_PREPARED)) ||
      (handoff.phase == WAIT_OUTPUT && (p == AuxCore::API_WAIT_OUTPUT || p == AuxCore::API_RUNNING)) ||
      ((handoff.phase == TRANSFERRING || handoff.phase == WAIT_MOTOR_DONE) && (p == AuxCore::API_RUNNING || p == AuxCore::API_DONE)) ||
      (handoff.phase == WAIT_EMPTY && p == AuxCore::API_DONE);
    if (!matching) { haltAll(true, "AUX_PHASE_MISMATCH"); return; }
  }
  if (MainCore::state == MainCore::WAIT_AUX_READY && handoff.phase == NONE) {
    handoff = Handoff{}; handoff.phase = NEED_SETTINGS; handoff.origin = lastOrigin;
    handoff.route = MainCore::cycle.route; handoff.passage = MainCore::cycle.id;
    strcpy(handoff.session, MainCore::session); handoff.missing = 255;
    LINK_LOG("LINK_BEGIN SESSION=%s PASSAGE=%lu ORIGIN=%s ROUTE=%s",
             handoff.session, handoff.passage, originName(handoff.origin), MainCore::routeName());
  }
  if (!active()) return;
  if (!handoff.passage || handoff.passage != MainCore::cycle.id ||
      strcmp(handoff.session, MainCore::session) || handoff.route != MainCore::cycle.route) {
    haltAll(true, "AUX_CONTEXT_MISMATCH"); return;
  }
  if (handoff.phase == NEED_SETTINGS) {
    const int8_t dest = destinationFor(handoff.route);
    const bool originKnown = handoff.origin != UNKNOWN_ORIGIN;
    const uint32_t duration = originKnown ? transferMs[handoff.origin] : 0;
    const uint8_t missing = (!originKnown ? 1 : 0) | (!duration ? 2 : 0) | (dest < 0 ? 4 : 0);
    if (missing) {
      if (missing != handoff.missing) {
        handoff.missing = missing;
        LINK_LOG("LINK_WAIT_SETTINGS ORIGIN=%s MISSING_BITS=%u: 1=origin 2=time 4=map; NO_OUTPUT",
                 originName(handoff.origin), missing);
      }
      return;
    }
    if (!AuxCore::mainAuxOnClassified(static_cast<AuxCore::AuxRoute>(dest))) {
      haltAll(true, "AUX_PREPARE_REJECTED"); return;
    }
    handoff.destination = static_cast<AuxCore::AuxRoute>(dest); handoff.duration = duration;
    handoff.phase = PREPARING;
    LINK_LOG("LINK_PREPARING DEST=%d TRANSFER_MS=%lu ORIGIN=%s", dest, duration, originName(handoff.origin));
  } else if (handoff.phase == PREPARING && AuxCore::mainAuxReadyForHandoff()) {
    // Initiate handoff once, then wait for actual AUX PWM application before MAIN.
    // AUX's original 8-second clock remains anchored to its actual PWM-on time.
    if (!AuxCore::mainAuxOnHandoffEvent()) { haltAll(true, "AUX_START_REJECTED"); return; }
    handoff.phase = WAIT_OUTPUT;
  } else if (handoff.phase == WAIT_OUTPUT) {
    if (AuxCore::auxApi.phase == AuxCore::API_RUNNING && AuxCore::belt.output == AuxCore::auxApi.runPwm &&
        !AuxCore::belt.pending) {
      MainCore::timings[MainCore::T_TRANSFER] = handoff.duration;
      MainCore::timingSet[MainCore::T_TRANSFER] = true;
      const MainCore::State old = MainCore::state;
      MainCore::auxiliaryReady(false); afterCore(old);
      if (handoff.phase != ABORTED) {
        handoff.phase = TRANSFERRING;
        LINK_LOG("LINK_TRANSFER_REQUEST ORIGIN=%s MS=%lu AUX_PWM=%d; POSITION=TIME_ESTIMATE",
                 originName(handoff.origin), handoff.duration, AuxCore::belt.output);
      }
    }
  } else if (handoff.phase == TRANSFERRING) {
    if (MainCore::state == MainCore::WAIT_CLEAR && !MainCore::motorOutput) handoff.phase = WAIT_MOTOR_DONE;
    else if (AuxCore::auxIsDone()) { haltAll(true, "AUX_DONE_BEFORE_MAIN_TRANSFER_END"); return; }
  }
  if (handoff.phase == WAIT_MOTOR_DONE && AuxCore::mainAuxMotorFinished()) {
    handoff.phase = WAIT_EMPTY;
    LINK_LOG("LINK_WAIT_OPERATOR_EMPTY PASSAGE=%lu INPUT_ALLOWED=0 PHYSICAL_EXIT=UNVERIFIED", handoff.passage);
  }
}
bool settingsAllowed() {
  const bool stopped = MainCore::state == MainCore::IDLE || MainCore::benchEditable();
  return allOutputsOff() && (stopped || (MainCore::state == MainCore::WAIT_AUX_READY && handoff.phase == NEED_SETTINGS));
}
void status() {
  LINK_LOG("LINK_STATUS PHASE=%s ORIGIN=%s PASSAGE=%lu INPUT_ALLOWED=%u",
           phaseName(), originName(lastOrigin), handoff.passage, MainCore::state == MainCore::SEEK_TOP);
  LINK_LOG("SET_TRANSFER_TOP=%lu SET_TRANSFER_SIDE=%lu ZERO=UNSET MAX=%lu",
           transferMs[0], transferMs[1], MainAuxSettings::MAX_TRANSFER_MS);
  LINK_LOG("MAP_LABEL=%d MAP_PIN=%d MAP_LENS=%d UNSET=-1 LEFT=0 RIGHT=1 END=2 HOLD=3_FIXED",
           mapping[0], mapping[1], mapping[2]);
  LINK_LOG("LINK_AUX PHASE=%u READY=%u PREPARED=%u DONE=%u PWM=%d PENDING=%d STOP_LATCH=%u",
           AuxCore::auxApi.phase, AuxCore::auxIsReady(), AuxCore::auxIsPrepared(), AuxCore::auxIsDone(),
           AuxCore::belt.output, AuxCore::belt.pending, AuxCore::stopLatched);
}
void help() {
  LINK_LOG("MAIN_SORTING_TEST v1.4 | MAIN_AUX_INTEGRATION v0.1 | Mega / 115200 / Newline");
  LINK_LOG("HOME1 -> HOME2 -> START: original normal paths. TEST CAM_PASS / MCP_PASS / SIDE_PASS");
  LINK_LOG("TEST CAM_LENS_MISSING / MCP_LABEL_MISSING / LEFT_PIN_MISSING / RIGHT_PIN_MISSING / TOP_HOLD / SIDE_HOLD");
  LINK_LOG("SET_TRANSFER_TOP ms / SET_TRANSFER_SIDE ms: 0=UNSET, max5000; separate origin measurements");
  LINK_LOG("MAP MCP_LABEL_MISSING|MCP_PIN_MISSING|CAM_LENS_MISSING LEFT|RIGHT|END|UNSET: RAM bench assignment");
  LINK_LOG("VERIFYEMPTY: OPERATOR belt/chute check; after cancel RESUME, then CLEAR; never auto restart");
  LINK_LOG("STOP/! cancels BOTH belts and pending moves; DETACH releases all servo signals");
  LINK_LOG("STATUS / LINK_STATUS / HELP; original TOP/SIDE/MOVE2/S1/S2/SET/SESSION/results remain");
  LINK_LOG("LABEL_POLICY and CHOOSE remain explicit bench choices, not finalized team policies");
  LINK_LOG("SET_TRANSFER and external/TEST AUX_READY are disabled: same-Mega adapter owns readiness");
  LINK_LOG("NO automatic physical exit/empty/DB proof; original AUX presets/time/directions retained");
}
void dispatch(char *line) {
  for (char *p = line; *p; ++p) if (*p >= 'a' && *p <= 'z') *p -= 'a' - 'A';
  char copy[MainCore::LINE_SIZE]; strcpy(copy, line);
  char *tokens[8], *ctx = NULL; uint8_t n = 0;
  for (char *p = strtok_r(copy, " \t", &ctx); p && n < 8; p = strtok_r(NULL, " \t", &ctx)) tokens[n++] = p;
  if (!n) return;
  const char *cmd = tokens[0];
  if (n == 1 && (!strcmp(cmd, "STOP") || !strcmp(cmd, "DETACH") || !strcmp(cmd, "BENCH"))) {
    if (!strcmp(cmd, "BENCH")) MainCore::liveMode = false;
    haltAll(false, !strcmp(cmd, "BENCH") ? "BENCH_MANUAL_TAKEOVER" : "USER_STOP", !strcmp(cmd, "DETACH")); return;
  }
  if (n == 1 && !strcmp(cmd, "STATUS")) { status(); MainCore::printStatus(); return; }
  if (n == 1 && !strcmp(cmd, "LINK_STATUS")) { status(); return; }
  if (n == 1 && !strcmp(cmd, "HELP")) { help(); return; }
  if (!strcmp(cmd, "SET_TRANSFER") || !strcmp(cmd, "AUX_READY") ||
      (n == 2 && !strcmp(cmd, "TEST") && !strcmp(tokens[1], "AUX_READY"))) {
    LINK_LOG("REJECT INTEGRATION_OWNS_AUX_READY: use separate transfer settings; no movement"); return;
  }
  if (!strcmp(cmd, "SET_TRANSFER_TOP") || !strcmp(cmd, "SET_TRANSFER_SIDE")) {
    uint32_t value;
    if (n != 2 || !settingsAllowed() || !MainCore::number(tokens[1], MainAuxSettings::MAX_TRANSFER_MS, value)) {
      LINK_LOG("ERROR TRANSFER_SETTING_REQUIRES_STOPPED_VALID_VALUE"); return;
    }
    transferMs[!strcmp(cmd, "SET_TRANSFER_TOP") ? 0 : 1] = value;
    LINK_LOG("OK %s=%lu RAM_ONLY NOT_MEASURED", cmd, value); return;
  }
  if (!strcmp(cmd, "MAP")) {
    if (n != 3 || !settingsAllowed()) { LINK_LOG("ERROR MAP_REQUIRES_STOPPED_THREE_TOKENS"); return; }
    const int index = !strcmp(tokens[1], "MCP_LABEL_MISSING") ? 0 : !strcmp(tokens[1], "MCP_PIN_MISSING") ? 1 :
                      !strcmp(tokens[1], "CAM_LENS_MISSING") ? 2 : -1;
    const int value = !strcmp(tokens[2], "LEFT") ? 0 : !strcmp(tokens[2], "RIGHT") ? 1 :
                      !strcmp(tokens[2], "END") ? 2 : !strcmp(tokens[2], "UNSET") ? -1 : -2;
    if (index < 0 || value == -2) { LINK_LOG("ERROR MAP_VALUE"); return; }
    mapping[index] = static_cast<int8_t>(value);
    LINK_LOG("OK MAP %s=%s RAM_BENCH_ONLY NOT_TEAM_POLICY", tokens[1], tokens[2]); return;
  }
  if (n == 1 && !strcmp(cmd, "VERIFYEMPTY")) {
    if (!allOutputsOff() || (MainCore::state != MainCore::WAIT_CLEAR && MainCore::state != MainCore::STOPPED &&
        MainCore::state != MainCore::FAULT) || !AuxCore::mainAuxOperatorConfirmedEmpty()) {
      LINK_LOG("REJECT VERIFYEMPTY: finish/stop motion then inspect actual belt/chute"); return;
    }
    handoff.phase = EMPTY_CONFIRMED;
    LINK_LOG("OPERATOR_AUX_EMPTY_ACK PHYSICAL_SENSOR_PROOF=0 NO_AUTOMATIC_RESTART"); return;
  }
  if (n == 1 && !strcmp(cmd, "RESUME")) {
    if (!allOutputsOff() || AuxCore::auxApi.phase != AuxCore::API_IDLE || AuxCore::auxAuto.needsEmptyConfirmation ||
        MainCore::liveMode || (MainCore::state != MainCore::STOPPED && MainCore::state != MainCore::FAULT)) {
      LINK_LOG("REJECT RESUME: stopped BENCH + VERIFYEMPTY after cancellation required"); return;
    }
    char resume[] = "resume"; AuxCore::handleLine(resume); // Reuse original explicit resume, no motion.
    MainCore::handleLine(line);
    if (MainCore::state == MainCore::IDLE && !MainCore::cycle.id) {
      handoff = Handoff{}; lastOrigin = UNKNOWN_ORIGIN;
    }
    return;
  }
  if (n == 1 && (!strcmp(cmd, "START") || !strcmp(cmd, "CLEAR"))) {
    if (!AuxCore::auxIsReady() || (handoff.phase != NONE && handoff.phase != EMPTY_CONFIRMED)) {
      LINK_LOG("REJECT AUX_NOT_READY_OR_EMPTY_UNCONFIRMED: no next-product release"); return;
    }
  }
  if ((!strcmp(cmd, "TOP") || !strcmp(cmd, "SIDE") || !strcmp(cmd, "MOVE2")) && !AuxCore::auxIsReady()) {
    LINK_LOG("REJECT MAIN_JOG_WHILE_AUX_UNRESOLVED"); return;
  }
  rememberOrigin(); const MainCore::State before = MainCore::state;
  MainCore::handleLine(line); afterCore(before); rememberOrigin();
  if (n == 1 && !strcmp(cmd, "CLEAR") && MainCore::state == MainCore::IDLE && !MainCore::cycle.id) {
    handoff = Handoff{}; lastOrigin = UNKNOWN_ORIGIN;
  }
}
void pumpLogs() {
  // Both originals keep their own bounded queues; share one complete-line writer.
  for (uint8_t budget = 0; budget < 32 && Serial.availableForWrite() > 0; ++budget) {
    if (txOwner < 0) {
      const bool mainHas = MainCore::logHead != MainCore::logTail;
      const bool auxHas = AuxCore::logHead != AuxCore::logTail;
      if (!mainHas && !auxHas) return;
      txOwner = auxHas && (preferAux || !mainHas) ? 1 : 0;
    }
    uint16_t &tail = txOwner ? AuxCore::logTail : MainCore::logTail;
    const char c = txOwner ? AuxCore::logBuffer[tail] : MainCore::logBuffer[tail];
    tail = (tail + 1) % (txOwner ? AuxCore::LOG_SIZE : MainCore::LOG_SIZE);
    Serial.write(static_cast<uint8_t>(c));
    if (c == '\n') { preferAux = txOwner == 0; txOwner = -1; }
  }
}
void begin() {
  // MAIN's unused D5/D6/D10 LOW initialization happens BEFORE AUX takes D5/D6/D11.
  MainCore::setup(); AuxCore::setup();
  // Suppress obsolete standalone help only. No queued motion/servo is created.
  MainCore::logHead = MainCore::logTail = 0; MainCore::droppedLogs = 0;
  AuxCore::logHead = AuxCore::logTail = 0; AuxCore::droppedLogs = 0;
  help();
}
void inputFailure(const char *reason) {
  if (active()) haltAll(true, reason);
  else {
    const MainCore::State before = MainCore::state;
    MainCore::badInput(reason); afterCore(before);
  }
}
void update() {
  service();
  if (MainCore::inputLength && MainCore::elapsedMs(millis(), MainCore::lastInputAt) >= 1000) {
    MainCore::inputLength = 0; MainCore::discardLine = true;
    inputFailure("PARTIAL_LINE_TIMEOUT");
  }
  for (uint8_t n = 0; n < 24 && Serial.available() > 0; ++n) {
    const char c = static_cast<char>(Serial.read()); MainCore::lastInputAt = millis();
    if (c == '!') { haltAll(false, "USER_BANG"); MainCore::inputLength = 0; MainCore::discardLine = true; }
    else if (c == '\n' || c == '\r') {
      if (!MainCore::discardLine && MainCore::inputLength) {
        MainCore::inputLine[MainCore::inputLength] = 0; dispatch(MainCore::inputLine);
      }
      MainCore::inputLength = 0; MainCore::discardLine = false;
    } else if (!MainCore::discardLine) {
      if ((c < 32 && c != '\t') || static_cast<uint8_t>(c) > 126 || MainCore::inputLength >= MainCore::LINE_SIZE - 1) {
        MainCore::inputLength = 0; MainCore::discardLine = true;
        inputFailure("INVALID_OR_OVERLONG_LINE");
      } else MainCore::inputLine[MainCore::inputLength++] = c;
    }
    service();
  }
  service(); pumpLogs();
}
}
#undef LINK_LOG
