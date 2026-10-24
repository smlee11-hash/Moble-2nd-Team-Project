// Actual integration firmware plus the existing host-only Arduino/Servo fixture.
#define main historical_integration_fixture_main
#include "../integration/main_aux_sorting/test.cpp"
#undef main
namespace E = MainAux::Environment;

void flush() { for (unsigned i = 0; i < 200; ++i) I::update(); }
void fresh() { reset(); flush(); Serial.output.clear(); }
void beginResponse() {
  E::lastSampleAt = hostNow - MainAuxSettings::ENV_SAMPLE_MS;
  I::update(); CHECK(E::samplePhase == E::START_LOW);
  tick(19); CHECK(E::samplePhase == E::START_LOW);
  tick(); CHECK(E::samplePhase == E::RECEIVING && E::hostInterruptAttached);
}
void sendFrame(uint8_t h, uint8_t t, uint8_t hf = 0, uint8_t tf = 0, bool checksum = true) {
  beginResponse();
  uint8_t data[5] = {h, hf, t, tf, static_cast<uint8_t>(h + hf + t + tf + (checksum ? 0 : 1))};
  uint32_t clock = E::nowUs();
  E::captureEdge(false, clock += 30); E::captureEdge(true, clock += 80); E::captureEdge(false, clock += 80);
  for (unsigned bit = 0; bit < 40; ++bit) {
    E::captureEdge(true, clock += 50);
    E::captureEdge(false, clock += (data[bit / 8] & (128 >> (bit % 8))) ? 70 : 27);
  }
  // Test time remains monotonic, including micros wrap near UINT32_MAX.
  hostNow += static_cast<uint32_t>(clock - E::nowUs()) / 1000UL;
  E::hostSubMillisecondUs = clock % 1000UL;
  CHECK(E::receivePhase == E::RX_DONE); I::update();
  E::hostSubMillisecondUs = 0;
  CHECK(E::samplePhase == E::SAMPLE_IDLE && !E::hostInterruptAttached);
}
void expectSet(const std::string& value, const char* reply) {
  Serial.output.clear(); command("ENV_SET," + value); flush();
  CHECK(Serial.output.find(reply) != std::string::npos);
}
int main() {
  unsigned count = 0; const char *current = "";
  const auto run = [&](const char *name, const std::function<void()> &f) {
    current = name; f(); ++count; std::cout << "PASS " << name << "\n";
  };
  try {
    run("boot reservation and no motor servo motion", [] {
      reset(); flush(); allOff(); CHECK(hostServoEvents.empty());
      CHECK(MainAuxSettings::ENV_DHT_PIN == 18 && MainAuxSettings::ENV_BUZZER_PIN == 8);
      CHECK(Serial.output.find("ENV_READY,DHT11,MEGA_INTEGRATED,115200\n") != std::string::npos);
      CHECK(M::timings[0] == 670 && M::timings[1] == 900 && M::timings[2] == 2500 && M::droppedLogs == 0);
      CHECK(A::auxAuto.runMs == 9500 && A::positions[2] == 157000L);
    });
    run("normal DHT11 integer and fractional frame", [] { fresh(); sendFrame(50, 24, 5, 3); CHECK(E::valid && E::humidity == 505 && E::temperature == 243 && E::state == E::NORMAL); allOff(); });
    run("DHT11 negative byte follows submitted DHT interpretation", [] { fresh(); sendFrame(50, 1, 0, 0x82); CHECK(E::valid && E::temperature == -18); command("ENVSTATUS"); flush(); CHECK(Serial.output.find(",-1.8,50.0,NORMAL,0,1\n") != std::string::npos); });
    run("invalid checksum never fabricates value", [] { fresh(); sendFrame(50, 24, 0, 0, false); CHECK(!E::valid && E::state == E::SENSOR_ERROR); allOff(); });
    run("invalid humidity and decimal bytes rejected", [] { fresh(); sendFrame(101, 24); CHECK(!E::valid); sendFrame(50, 24, 10); CHECK(!E::valid); sendFrame(50, 24, 0, 0x10); CHECK(!E::valid); });
    run("missing sensor timeout remains independent of MCU", [] { fresh(); beginResponse(); tick(8); CHECK(E::samplePhase == E::SAMPLE_IDLE && !E::valid && M::state == M::IDLE && !A::stopLatched); allOff(); });
    run("bad response pulse safely aborts measurement", [] { fresh(); beginResponse(); const auto us = E::nowUs(); E::captureEdge(false, us + 20); E::captureEdge(true, us + 30); CHECK(E::receivePhase == E::RX_BAD); I::update(); CHECK(E::samplePhase == E::SAMPLE_IDLE && !E::valid); });
    run("incomplete bit stream is bounded", [] { fresh(); beginResponse(); const auto us = E::nowUs(); E::captureEdge(false, us + 20); E::captureEdge(true, us + 100); E::captureEdge(false, us + 180); E::captureEdge(true, us + 230); tick(8); CHECK(!E::valid && E::receivePhase == E::RX_OFF); });
    run("last good reading kept briefly then seven second stale", [] { fresh(); sendFrame(50, 24); const auto good = E::lastGoodAt; sendFrame(50, 24, 0, 0, false); CHECK(E::valid); hostNow = good + 6999; I::update(); CHECK(E::valid); hostNow = good + 7000; I::update(); CHECK(!E::valid && E::state == E::SENSOR_ERROR); });
    run("explicit ENVSTATUS never reports expired sample as valid", [] { fresh(); sendFrame(50, 24); Serial.output.clear(); hostNow = E::lastGoodAt + 7000; command("ENVSTATUS"); flush(); CHECK(!E::valid && Serial.output.find(",nan,nan,SENSOR_ERROR,0,0\n") != std::string::npos); });
    run("good sample recovers sensor error without equipment commands", [] { fresh(); sendFrame(50, 24); hostNow = E::lastGoodAt + 7000; I::update(); CHECK(!E::valid); sendFrame(48, 25); CHECK(E::valid && E::state == E::NORMAL && M::state == M::IDLE); });
    run("warning enter and hysteresis exit", [] { fresh(); sendFrame(65, 27); CHECK(E::state == E::WARNING); sendFrame(63, 27); CHECK(E::state == E::WARNING); sendFrame(62, 27); CHECK(E::state == E::NORMAL); sendFrame(50, 28); CHECK(E::state == E::WARNING); sendFrame(50, 27, 0, 1); CHECK(E::state == E::WARNING); sendFrame(50, 27); CHECK(E::state == E::NORMAL); });
    run("critical enter keep then warning and normal", [] { fresh(); sendFrame(50, 35); CHECK(E::state == E::CRITICAL); sendFrame(50, 33, 0, 1); CHECK(E::state == E::CRITICAL); sendFrame(76, 33); CHECK(E::state == E::WARNING); sendFrame(62, 27); CHECK(E::state == E::NORMAL); sendFrame(80, 20); CHECK(E::state == E::CRITICAL); allOff(); CHECK(M::state == M::IDLE && M::cycle.product == M::UNKNOWN_PRODUCT); });
    run("ENV line exact nine fields invalid", [] { fresh(); command("ENVSTATUS"); flush(); const auto first = Serial.output.find("ENV,1,"); CHECK(first != std::string::npos); const auto line = Serial.output.substr(first, Serial.output.find('\n', first) - first); CHECK(std::count(line.begin(), line.end(), ',') == 8); CHECK(line.find(",nan,nan,SENSOR_ERROR,0,0") != std::string::npos); });
    run("ENV line exact decimal valid and monotonic sequence", [] { fresh(); sendFrame(50, 24); command("ENVSTATUS"); flush(); CHECK(Serial.output.find(",24.0,50.0,NORMAL,0,1\n") != std::string::npos); const auto seq = E::sequence; command("ENVSTATUS"); CHECK(E::sequence == seq + 1); });
    run("sample and report two second intervals no tight loop retry", [] { fresh(); const auto at = E::lastSampleAt; hostNow = at + 1999; I::update(); CHECK(E::samplePhase == E::SAMPLE_IDLE && E::sequence == 0); ++hostNow; I::update(); CHECK(E::samplePhase == E::START_LOW && E::sequence == 1); tick(20); tick(8); CHECK(E::samplePhase == E::SAMPLE_IDLE); tick(1000); CHECK(E::samplePhase == E::SAMPLE_IDLE); });
    run("settings accepted only real idle bench and ack decimals", [] { fresh(); expectSet("30.0,65.0,35.0,80.0", "ENV_ACK,SET,30.0,65.0,35.0,80.0\n"); CHECK(E::warningTemperature == 300 && E::criticalHumidity == 800); allOff(); });
    run("threshold exact zero and maximum accepted", [] { fresh(); expectSet("0,0,60,100", "ENV_ACK,SET,0.0,0.0,60.0,100.0\n"); });
    run("threshold trailing decimal zeros accepted without rounding", [] { fresh(); expectSet("28.000,65.00,35.0,80.000", "ENV_ACK,SET,28.0,65.0,35.0,80.0\n"); });
    run("threshold malformed finite range and exact count rejected", [] { for (const auto *bad : {"", "1,2,3", "1,2,3,4,5", "28.1X,65,35,80", "nan,65,35,80", "inf,65,35,80", "-1,65,35,80", "35,65,35,80", "28,80,35,80", "28,65,60.1,80", "28,65,35,100.1", "28000,65,35,80", "28.11,65,35,80", "28.,65,35,80", "28,65,35,80 "}) { fresh(); expectSet(bad, "ENV_ERR,BAD_THRESHOLDS\n"); CHECK(E::warningTemperature == 280); allOff(); } });
    run("settings LIVE rejected without changing control state", [] { fresh(); command("MODE LIVE"); expectSet("30,65,35,80", "ENV_ERR,BUSY\n"); CHECK(M::liveMode && E::warningTemperature == 280 && M::state == M::IDLE); });
    run("settings outstanding product stopped fault and pending rejected", [] { for (int condition = 0; condition < 6; ++condition) { fresh(); if (condition == 0) M::cycle.id = 1; if (condition == 1) M::state = M::STOPPED; if (condition == 2) M::state = M::FAULT; if (condition == 3) I::manual.active = true; if (condition == 4) M::axes[0].moving = true; if (condition == 5) A::belt.pending = 128; char line[] = "ENV_SET,30,65,35,80"; E::handleCommand(line); for (int n = 0; n < 20; ++n) I::pumpLogs(); CHECK(Serial.output.find("ENV_ERR,BUSY\n") != std::string::npos); CHECK(E::warningTemperature == 280); } });
    run("MUTE UNMUTE affects buzzer only and reports ack", [] { fresh(); E::state = E::CRITICAL; hostNow = 2050; I::update(); CHECK(E::hostToneHz == 2500); command("MUTE"); flush(); CHECK(E::muted && E::hostToneHz == 0 && M::state == M::IDLE); CHECK(Serial.output.find("ENV_ACK,MUTE\n") != std::string::npos); command("UNMUTE"); flush(); CHECK(!E::muted && E::hostToneHz == 2500); CHECK(Serial.output.find("ENV_ACK,UNMUTE\n") != std::string::npos); allOff(); });
    run("STOP accepted during twenty ms DHT start LOW without waiting", [] { fresh(); homes(); command("START"); state(M::SEEK_TOP); E::lastSampleAt = hostNow - MainAuxSettings::ENV_SAMPLE_MS; I::update(); CHECK(E::samplePhase == E::START_LOW); const auto at = hostNow; command("STOP"); CHECK(M::state == M::STOPPED && E::samplePhase == E::START_LOW && hostNow == at); allOff(); });
    run("STOP accepted while DHT response capture active", [] { fresh(); homes(); command("START"); state(M::SEEK_TOP); beginResponse(); const auto at = hostNow; command("STOP"); CHECK(M::state == M::STOPPED && hostNow == at); allOff(); CHECK(E::samplePhase == E::RECEIVING); });
    run("bang preempts environment partial line", [] { fresh(); homes(); command("START"); state(M::SEEK_TOP); Serial.input += "ENV_SET,30!START\n"; while (Serial.available()) I::update(); CHECK(M::state == M::STOPPED); allOff(); });
    run("PING and MCU STATUS preserved while capture active", [] { fresh(); command("SESSION ENV_CASE"); beginResponse(); command("PING ENV_CASE"); command("STATUS"); command("ENVSTATUS"); flush(); CHECK(M::heartbeatSeen && !strcmp(M::session, "ENV_CASE")); CHECK(Serial.output.find("PONG SESSION=ENV_CASE\n") != std::string::npos); CHECK(Serial.output.find("STATUS STATE=IDLE MODE=BENCH SESSION=ENV_CASE") != std::string::npos); CHECK(Serial.output.find("MANUAL_STATUS V=1 SESSION=ENV_CASE") != std::string::npos); CHECK(Serial.output.find("ENV,1,") != std::string::npos); });
    run("UART blockage never delays sensor timeout or STOP", [] { fresh(); homes(); command("START"); state(M::SEEK_TOP); Serial.txBlocked = true; for (unsigned i = 0; i < 30; ++i) command("STATUS"); tick(5000); CHECK(M::state == M::FAULT && !strcmp(M::lastReason, "SENSOR_TIMEOUT")); allOff(); CHECK(M::droppedLogs > 0); command("!"); CHECK(M::state == M::FAULT); allOff(); Serial.txBlocked = false; });
    run("environment and both core logs preserve complete lines", [] { fresh(); M::queueLog_P(PSTR("MAIN_SENTINEL")); A::queueLog_P(PSTR("AUX_SENTINEL")); command("ENVSTATUS"); flush(); CHECK(Serial.output.find("MAIN_SENTINEL\n") != std::string::npos); CHECK(Serial.output.find("AUX_SENTINEL\n") != std::string::npos); CHECK(Serial.output.find(",nan,nan,SENSOR_ERROR,0,0\n") != std::string::npos); });
    run("millis and micros rollover bounded without false stale", [] { reset(0xfffffff0UL); flush(); sendFrame(50, 24); CHECK(E::valid); const auto good = E::lastGoodAt; hostNow = good + 6999; I::update(); CHECK(E::valid); hostNow = good + 7000; I::update(); CHECK(!E::valid); });
    run("pulse clock rollover across forty bits", [] { fresh(); hostNow = 4294947UL; E::hostSubMillisecondUs = 0; sendFrame(50, 24); CHECK(E::valid && E::temperature == 240); });
    run("failed environment measurement never converts quality or recovery", [] { fresh(); M::state = M::STOPPED; M::cycle.id = 12; M::cycle.top = M::DEFECT; M::cycle.defects = 1; beginResponse(); tick(10); command("MUTE"); CHECK(M::state == M::STOPPED && M::cycle.id == 12 && M::cycle.top == M::DEFECT && M::cycle.defects == 1); allOff(); });
    std::cout << "PASS " << count << " environment MCU groups; host simulation only, no COM or physical device\n";
    return 0;
  } catch (const std::exception &e) { std::cerr << "FAIL " << current << ": " << e.what() << " after " << count << " groups\n"; return 1; }
}
