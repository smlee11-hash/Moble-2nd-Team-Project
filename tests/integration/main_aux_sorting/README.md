# INT-02 장비 없는 메인·보조 통합 시험

2026-10-21, MSVC x64 C++17. 실제 MainAuxController.cpp와 수정하지 않은 메인/보조 원본을 함께 컴파일한다. 기존 tests/bench/main_sorting/stubs의 FakeSerial·센서·PWM·Servo 명령 기록을 사용한다. COM/USB/실제 기구에 접근하지 않는다.

Visual Studio의 x64 Native Tools Command Prompt에서 저장소 루트 기준:

```bat
cl /nologo /std:c++17 /EHsc /W4 /utf-8 /D_CRT_SECURE_NO_WARNINGS /I tests\bench\main_sorting\stubs /Fe:"%TEMP%\main_aux_host.exe" /Fo:"%TEMP%\main_aux_host.obj" tests\integration\main_aux_sorting\test.cpp
"%TEMP%\main_aux_host.exe"
```

최종 결과: **PASS 47 host main-AUX integration groups; no physical device access**.

| 시험 묶음 | 확인한 사항 |
| --- | --- |
| 초기화/원본 기준 | 모터0·서보 미attach, 기존670/900/2500·S1/S2·보조5/60/160·±192·8초·속도60, 미정 시간/매핑 |
| 정상2경로 | 기존 카메라 S1, MCP 추가2500ms/S2, 보조 구동·D11 attach 없음 |
| 전달/경로 | TOP/SIDE 시간 분리, 미정 시 무출력, 렌즈/라벨/핀/HOLD, 명시 LABEL_POLICY/CHOOSE |
| 순서/완료 | 가이드 준비→실제 보조 PWM→메인 전달, 원본8초 시계, 작업자 비움 전 CLEAR/START 차단 |
| 예약/정지 | 보조1초 대기 중 메인 차단, 출력 대기 실패, 예약/양쪽 구동/메인 종료 후 STOP, DETACH3개 |
| 오류/복구 | 준비 거절/15초초과·출력 중단·상태 불일치·센서/AI 초과·LIVE heartbeat·추가 TOP, 명시 복구 후에도 무자동기동 |
| 회차/입력/로그 | 회차 불일치·만료 결과·중복 TEST, 외부 준비 우회 차단, 부분 입력/즉시!, 32bit 시계 순환, TX정체·줄 섞임 방지 |

기존 메인 단독 tests/bench/main_sorting/test.cpp도 재컴파일/실행하여 **PASS 96 host main-sort logic groups**를 확인했다. 이96개는 단독 회귀이며 새 통합47개와 구분한다.

모의100/200ms 및 불량↔경로 값은 fixture다. 실물에서 측정하거나 합의한 값이 아니다. Servo 스텁은 명령 캐시만 표현하므로 실제 회전·속도·첫 attach·유지토크·전원·벨트 관성·제품 미끄러짐·배출/비움·인터럽트/스택 성능은 검증하지 않는다. Mega 실대상 컴파일 결과와 메모리 경고는 통합 스케치 README에 별도로 기록했다.

## 센서/서보 중도 정지 문제 재현

repro_sensor_servo_guard.cpp는 실제펌웨어를바꾸지않고공유된test.cpp의스텁/도우미를재사용한다. 연속TOP LOW 대조, 배출중TOP HIGH→LOW 재감지, 배출중SIDE감지를비교한다. PASS는의도한FAULT/중도정지를재현했다는뜻이며결함이해결됐다는뜻이아니다.

```bat
cl /nologo /std:c++17 /EHsc /W4 /utf-8 /D_CRT_SECURE_NO_WARNINGS /I tests\bench\main_sorting\stubs /Fe:"%TEMP%\sensor_servo_repro.exe" /Fo:"%TEMP%\sensor_servo_repro.obj" tests\integration\main_aux_sorting\repro_sensor_servo_guard.cpp
"%TEMP%\sensor_servo_repro.exe"
```

게시 전 검증본에서 기존96그룹·통합47그룹 및 재현/대조3그룹을 모두 재실행해 통과했다. 재현3그룹의 PASS는 알려진 결함 조건을 재현한 결과이며 해결 완료가 아니다.


## 기존 메인 회귀 시험 실행

같은 x64 Native Tools Command Prompt에서 저장소 루트 기준:

```bat
cl /nologo /std:c++17 /EHsc /W4 /utf-8 /D_CRT_SECURE_NO_WARNINGS /I tests\bench\main_sorting\stubs /Fe:"%TEMP%\main_sort_host.exe" /Fo:"%TEMP%\main_sort_host.obj" tests\bench\main_sorting\test.cpp
"%TEMP%\main_sort_host.exe"
```
