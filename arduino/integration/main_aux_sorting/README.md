# 현재 Mega 통합 펌웨어 — 메인·보조·수동 제어 v0.4

이 폴더가 현재 MFC와 연결하는 공식 Mega 실행 소스다. 메인·보조를 각각 업로드하지 않고, 이 폴더의 `main_aux_sorting.ino`를 전체 저장소 구조 안에서 컴파일한다. 경로 정리는 기존 실행 소스를 그대로 옮긴 것이며 공정·핀·시간·각도·프로토콜을 변경하지 않는다.

## 담당별 수정 위치

| 범위 | 저장소 루트 기준 경로 |
| --- | --- |
| 메인·보조 연결, 준비·복구·라벨 정책 | `arduino/integration/main_aux_sorting/MainAuxController.cpp`와 `Settings.h` |
| 수동 제어 계약 | 같은 폴더의 `ManualControl.inc` |
| 메인 센서·정상 S1/S2 코어 | `arduino/bench/main_sorting_test/main_sorting_test.ino` |
| 보조 벨트·가이드 코어 | `sorting/bench/aux_sensorless_main_bridge_D11/` |
| 장비 없는 회귀 시험 | `tests/final_handoff/`와 `tests/integration/main_aux_sorting/` |

기존 `arduino/manual_v03_20261023/`는 안내문만 남긴 이전 경로다. 교체 전 독립 벤치와 이전 안내문은 `archive/standalone/`에 보존하며 현재 통합 프로그램에서는 참조하지 않는다.

## 유지한 설정과 실제 확인 범위

- 메인 D2/D3, 보조 D5/D6, TOP D22·SIDE D24, S1 D12·S2 D13·가이드 D11.
- TOP 670ms·SIDE 900ms·SIDE→S2 2500ms, 메인 PWM128, 필터5ms, S1 180→0→180·S2 0→180→0, 명령 변화율220도/초.
- TOP→보조 8000ms·SIDE→보조4500ms. 메인 출력 시작 후 보조 시작 대기는 각각6000ms·1000ms. 보조 자동 출력9500ms·PWM192·가이드 중앙5°/좌60°/우160°.
- 라벨 불량도 SIDE를 검사하며 라벨 경로는 유지한다. 라벨·좌우 핀 원본 불량 원인을 함께 보존한다. LABEL→LEFT, PIN→END, LENS→RIGHT.
- 부팅은 자동 구동·서보 attach를 수행하지 않는다. STOP/!는 두 벨트·예약과 추가 서보 명령 진행을 취소한다. 복구 또는 재연결만으로 자동 재출발하지 않는다.
- 2026-10-23 사용자 승인으로 COM4에 v0.4를 업로드하고 `MANUAL_STATUS V=1`·`AUX_RUN_MS=9500`·초기 정지 출력을 조회했다. 오늘 경로 정리에서는 장비 연결·업로드·구동을 하지 않는다.
- 실제 시험의 정상 카메라 배출·렌즈 오판 및 서보3 고장은 `PROJECT_STATUS.md`가 기준이다. 소프트웨어 출력 종료는 물리 정지·수거·축 위치 확인과 다르다.

## 컴파일만 수행

저장소 루트의 PowerShell에서:

```powershell
& .\arduino\integration\main_aux_sorting\compile.ps1
```

기존 설치 Arduino CLI와 Servo 라이브러리를 사용한다. helper는 현재 checkout의 `build/mega`를 기본으로 사용하고, 실제 compiler dependency에 위 메인·보조·수동 소스가 선택됐는지 확인한다. 출력 폴더를 바꾸면서 다른 보존 소스가 선택되는 경우 성공으로 취급하지 않는다. 포트 선택·업로드·장비 명령은 포함하지 않는다.

## 장비 없는 시험

Windows에서 `tests/final_handoff/run_checks.cmd`를 실행한다. 현재 작업 폴더와 관계없이 저장소 루트에서 시험하고 `build/host`에 결과를 남긴다. 기존 메인96·최종 smoke·S1 guard6·센서 guard3·라벨23·수동22그룹을 실행한다. 구형 `tests/integration/main_aux_sorting/test.cpp`의 47그룹은 smoke/guard 시험의 helper로 보존한 과거 기대값이며 현재 독립 통과 결과로 인용하지 않는다.

현재 컴파일 기준 프로그램57,852bytes·SRAM6,504/8,192(79%)로 잔여1,688bytes 경고가 남아 있다. 호스트 시험은 실제 전류·기구 간섭·서보3 상태·장시간 안정성을 검증하지 않는다.

## 수동 명령과 안전 계약

```text
MANUAL <external_session> <new_token> MAIN <pwm> <ms>
MANUAL <external_session> <new_token> AUX <signed_pwm> <ms>
MANUAL <external_session> <new_token> SERVO <1|2|3> <0..180>
```

외부 SESSION 일치·새 증가 token·BENCH·IDLE·회차0·예약 및 출력 종료·보조 준비/복구 조건이 필요하다. MFC의 물리 확인을 거쳐 한 번에 한 장치만 움직인다. PWM1..192·시간1..5000ms 제한과 실제 PWM ON 기준 계측을 유지한다. 서보 목표 변경은 자동 HOME/EJECT/preset을 덮어쓰지 않는다.

수동 중 `PING <external_session>`을 약1초마다 보내고 MCU의2500ms heartbeat 제한을 유지한다. `MANUAL_ACK`는 접수, `MANUAL_DONE ... PHYSICAL=UNMEASURED`는 명령 출력/램프 종료다. STOP 이후 기존 명령 재실행·자동 복구는 없다.

이 소스에는 별도 팀원 NC ESTOP 실험의 D26 입력과 DHT11 ENV 계약이 없다. ESTOP 지원·물리 비상정지 보장을 주장하거나 이를 우회하지 않는다. 상세 계약·기존 적용 기록은 `docs/MFC_MANUAL_CONTROL_20261023.md`와 `docs/MFC_MANUAL_DEPLOYMENT_20261023.md`를 읽는다.
