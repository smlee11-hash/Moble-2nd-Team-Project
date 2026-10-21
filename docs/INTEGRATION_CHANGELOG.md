# 통합 변경 기록

## 시험 전용 브랜치 범위 정정 — 2026-10-21 16:19 대한민국 표준시

사용자 요청에 따라 현재 브랜치의 파일을 통합 시험 코드·필수 원본/스텁·시험 문서로 한정했다. 최초 게시 때 main에서 상속된 일반 프로젝트 파일이 함께 보이던 구성을 후속 커밋으로 정리했다. 기존 이력·main·담당 브랜치·로컬 작업은 보존하며 펌웨어 로직은 변경하지 않았다. [Clone·Pull·사용 방법](GETTING_STARTED.md)을 추가했다.

아래의 21파일 선별·main 기반·전역 문서 수정 목록은 이전 작업 당시 기록이다. 그 전역 문서들은 이번 시험 전용 브랜치의 현재 구성에는 없다. 최신 상태는 [필수 인계](../ARDUINO_TEST_HANDOFF.md)를 따른다. 시험 후 브랜치 전체를 main에 병합하지 말고 필요한 변경만 검토해야 됨.

## arduino_test 게시 검증 및 TOP/배출 중단 인계 — 2026-10-21 16:04 KST

- 사용자 최신 정정: 문제는 복귀뿐 아니라 **배출 도중에도** 발생한다. 막대가 TOP에 다시 감지되면 TOP 재진입 가드가 제품 배출을 중간에 취소할 수 있다.
- 게시 스냅샷 검증: Mega53,292bytes/SRAM6,172bytes(잔여2,020·경고), 기존96·통합47그룹 재실행 통과. 연속TOP LOW 대조/TOP 재감지/SIDE 감지의3그룹에서 조건부 중도 정지를 재현했다. 자세한 원문은 [시험 증거](ARDUINO_TEST_RESULTS_20261021.md)에 있다.
- 원본/업로드 펌웨어의 제어 로직·핀·각도·시간·PWM은 그대로다. 실제 SIDE_FAULT 로그와 사용자 TOP 상황 설명 및 모의 재현을 구분한다. 센서 가드를 수정하거나 실물 문제가 해결됐다고 기록하지 않는다.
- 이번 Git 변경은 Arduino 코드·진단 시험·현재 인계 문서의21파일 선별본이다. 아래14파일 목록은 로컬 INT-02 최초 구현 당시 기록이다. MFC/비전/서버/원본·main·다른 feature의 변경은 포함하지 않는다.

## arduino_test 인계본의 현재 읽기 기준

[필수인계](../ARDUINO_TEST_HANDOFF.md) / [실제증거·판정](ARDUINO_TEST_RESULTS_20261021.md)를먼저읽는다. 이번브랜치는main5095e91기준Arduino선별본이며이하로컬작업b9f61ba/미커밋/게시금지설명은당시이력이다. 정상카메라S1의배출중단을포함해문제는아직미해결이다. TOP막대재감지에따른배출중단가능성을명시하고실물원인확정과모의재현을구분한다. 이파일은Arduino기록만선별했으며MFC코드변경은포함하지않는다.

## H02-01 서보 중도 정지 보고·SIDE 가드 충돌 모의 재현 / 2026-10-21 15:35 KST

- 사용자 관측: TEST CAM_PASS 후 서보가 회전하다 멈추고 원위치 복귀가 완료되지 않는다고 보고함. 이번 움직임의 최신 STATE/HALT 원문은 아직 미제공이므로 이전 SIDE_FAULT와 동일 원인으로 실물 확정하지 않음. 정상 카메라 배출 시험은 미완료/문제 보고 상태임.
- 원본 정상 시퀀스: S1 HOME180→EJECT0→안정화300/유지300ms→HOME180→안정화→MAIN_SEQUENCE_DONE. 동작 중FAULT/STOP이면 halt→freezeAxes가 moving=false/target=현재 명령 output으로 고정하여 HOME 복귀를 취소함.
- 원본 sideTooEarly에는 카메라 EJECT_OUT/EJECT_HOLD/EJECT_HOME/EJECT_SETTLE가 포함돼 있음. S1 배출/복귀 중SIDE가 새 감지되면 UNEXPECTED_SIDE_BEFORE_SIDE_MOVE로 중도 정지할 수 있음.
- 실제 통합cpp/원본과 기존호스트스텁을 포함한 임시 재현1건 실행: CAM_PASS→EJECT_OUT 200ms 후 S1 output_cmd136°/target0°, SIDE LOW5ms 주입→FAULT/SIDE_EARLY·target136°/output136°·HOME_READY0. 추가2초 후에도136° 명령 유지. **조건부 소프트웨어 재현 성공**이며 실물 원인 확정/실물 각도 계측/수정 완료는 아님. 기존47/96그룹을 새로 전체 실행한 것으로 세지 않음.
- 다음은 현재 STATUS 및 서보 멈춤 직전 HALT/STATE 로그를 받아 실물 원인을 대조함. 같은 가드가 원인이면 카메라 배출/복귀 중SIDE 감시 조건과 실제 기구 관계에 대한 최소 수정안을 검토하되 사용자 승인 전 원본/통합 코드 수정하지 않음. 다른 가드·시간/각도/PWM을 일괄 해제하지 않음.
- 임시 재현 소스/실행물은 Git제외 검증 폴더에만 있음. 통합/원본10파일 해시 동일. 장치 명령·펌웨어 업로드·전원/설정·Git 변경 없음.

## H02-01 — TEST CAM_PASS 거절 원인: SIDE 조기 감지 FAULT / 2026-10-21 14:44 KST

- 사용자 TEST 오류: TEST_REQUIRES_CURRENT_INSPECTION_WAIT. 후속 STATUS는 PASSAGE1/FAULT, REASON=UNEXPECTED_SIDE_BEFORE_SIDE_MOVE, REQUEST0, PRODUCT UNKNOWN/TOP NOT_RUN, 양쪽출력0/보조CANCELLED·STOP_LATCH1. S1/S2 HOME_READY1이며 서보 HOME 미준비가 이번 거절 원인이 아니다.
- 실제 메인 원본 serviceControl의 sideTooEarly 조건은 TOP탐색/지연/안정화/검사대기 및 카메라 S1 처리 단계에서 SIDE sequence가 시작 시 baseline과 다르면FAULT로 중단한다. 현재 SIDE_LOW0/CLEAR1이어도 과거 감지 sequence는 남으므로 이전 SIDE 감지로 중단될 수 있다.
- 판정: 이번 오류 원인은 검사대기120초 초과가 아니라 SIDE 조기 감지에 따른FAULT다. TEST 판정/서보 배출은 실행되지 않았다. 물리 원인(제품이 SIDE 영역에 걸침, 손/물체 개입, 감지 흔들림 등)은 아직 미확정이다. 감도/필터/670ms·900ms·가드 로직을 임의 변경하지 않는다.
- 다음 진단: FAULT 직전 SENSOR=SIDE LOW1 및 해당 LOW0/TOP/STATE/HALT 시각 로그를 확인해 이동 중/정지 후 감지 시점을 구분한다. 카메라가 TOP 정지 위치에서 실제 SIDE 감지 영역에 겹치는지도 사용자 관측으로 확인한다. 센서 위치/각도 변경은 필요성이 확인된 뒤 정지/전원차단 상태에서 사용자에게 안내한다.
- 복구 시 실제 구동 정지 확인→TOP에 남은 제품 회수/양쪽 센서 비움→VERIFYEMPTY/RESUME/CLEAR가 필요하다. TOP_CLEAR0인 현재 상태에서CLEAR를 반복해도 해결되지 않는다. 원인 확인 전 새START/TEST 반복을 요청하지 않는다.
- 에이전트 장치 명령·업로드·코드/설정/Git 변경 없음. 물리 원인이 코드 정책과 충돌할 때만 최소 변경안을 보고하고 사용자 승인 전 수정하지 않는다.

## H02-01 후속 — 회차1 TOP 감지·670ms 출력 정지 확인 / 2026-10-21 14:41 KST

- 사용자 제공 로그: START→WAIT_PRODUCT/PWM128→TOP LOW edge1327959/confirmed1327964→PASSAGE1→TOP_DELAY→출력OFF1328629(DETECT_ELAPSED670)→TOP_SETTLE/PWM0.
- 판정: 실제 USB 로그에서 센서 감지·5ms 필터·회차 생성·670ms 뒤 출력OFF 상태 전이를 확인했다. 실제 벨트 회전/물리 정지·투입 제품 종류/존재·상자 배출은 별도 관측 미보고이며 성공으로 추정하지 않는다. 앞선 무제품 START/STOP 시험의 사용자 STOP 입력·물리 정지 성공은 아직 확인되지 않았다.
- 다음은 안정화300ms 이후 WAIT_TOP_RESULT 또는 INSPECT VIEW=TOP 확인 후, 실제 제품이 카메라이면 TEST CAM_PASS, MCP면 TEST MCP_PASS 및 SIDE 대기 뒤TEST SIDE_PASS다. 제품이 없었는데 감지된 경우는 판정하지 않고 감지 상황을 확인한다. 검사기한120초가 지난 경우는 FAULT 복구 후 재시험하며 이전 회차 TEST를 재적용하지 않는다.
- 코드/설정/장치 명령·업로드·Git 변경 없음. 사용자 원문만 보존했다.

## H02-01 후속 — 사용자 모터 전원 재연결 / 2026-10-21 14:37 KST

- 사용자 “전원 다시 연결 했다 이제 뭐 해야됨”으로 모터용 외부전원 재연결을 보고했다. 앞선 미동작이 전원 분리 때문이었는지는 아직 단정하지 않고 재시험 결과로 확인한다. 에이전트가 전원/배선을 조작한 것은 아니다.
- 직전 펌웨어 상태는 SENSOR_TIMEOUT/FAULT·STOP_LATCH1·PASSAGE0이다. 다음 사용자 절차: 실제 제품/기구 비움 확인→VERIFYEMPTY→RESUME→CLEAR. HOME1/2를 확인·준비한 뒤 빈 벨트 START, 회전 여부 관측 후5초 기한 전 STOP. 구동/정지의 실제 결과는 아직 대기다.
- 이번 턴은 안내/기록만 수행했다. 장치 명령·재업로드·코드/설정·Git 변경 없음. 물리 구동 성공은 재시험 보고 전까지 미확인이다.

## H02-01 — START 접수 후 메인 벨트 미동작 보고 / 2026-10-21 14:33 KST

- 사용자 관측: 정상 카메라 시험3번에서 START를 입력했으나 벨트가 돌지 않음. 제품 배출 시험 실패/진행 불가이며 원인은 아직 미확정이다.
- 실제 로그: WAIT_PRODUCT/BENCH_LOCAL/PASSAGE0/MOTOR_PWM128, INPUT_ALLOWED1, MOTOR_OUTPUT_ON_AT_MS808950. 이후 OUTPUT_OFF AT_MS813952, FAULT/MOTOR_PWM0, HALT SENSOR_TIMEOUT, AUX_API_CANCELLED. 약5002ms 동안 TOP 감지가 없었으며 회차는 생성되지 않았다.
- 해석: START는 논리 준비 조건을 통과해 수락됐다. 소프트웨어 PWM 명령128을 실제 전압/회전 성공으로 해석하지 않는다. STOP_LATCH1은 타임아웃 후 보조 취소 결과이며 최초 START 거절 사유가 아니다. 정상 카메라/MCP 배출 성공은 미확인이다.
- 현재 상태: FAULT·양쪽 취소/정지래치. 재시도 전에 실제 벨트/제품을 확인하고 VERIFYEMPTY→RESUME→CLEAR가 필요하다. 자동 재시도하지 않는다.
- 다음 원인 확인: 업로드 전에 분리했던 모터용 외부전원을 구동 시험 전에 실제로 다시 연결했는지부터 한정 확인한다. 앞선 회로 전체 점검 완료는 유지하며 재배선/코드/시간/PWM 변경을 요구하지 않는다. 전원 연결이 확인되면 출력 경로/실제 장치 반응을 최소 시험으로 구분한다. 원인 확정 전 코드 수정 없음.
- 에이전트 장치 명령·업로드·설정/코드/Git 변경 없음. 사용자 원문은 로컬 검증 폴더에 보존했다.

## H01-03 — STATUS/LINK_STATUS 및 STOP 응답 확인 / 2026-10-21 14:27 KST

- 사용자 STATUS/LINK_STATUS: MAIN_PWM0/PWM_SETTING128, TOP670/SIDE900/MOVE2 2500, FILTER5, TOP/SIDE_CLEAR1, LINK phaseNONE/passage0, 보조READY1/PWM0/PENDING0/STOP_LATCH0. 전달시간TOP/SIDE0 및 불량매핑-1은 미정 상태를 유지함. S1/S2 SIGNAL0/KNOWN0/HOME_READY0은 아직 HOME 전 명령 상태이며 실제 축각도를 나타내지 않음.
- 이어 사용자가 제공한 최신 STOP 로그: STATE=STOPPED SESSION=BENCH_LOCAL PASSAGE=0 MOTOR_PWM=0, STOP_LATCH=1, HALT REASON=USER_STOP, REQUEST_INVALIDATED=0, AUX_API_CANCELLED. 현재 상태는 앞선 CLEAR/READY 로그보다 이 최신 STOP 결과를 우선함.
- 판정: 실제 USB 조회 응답·미정 설정/출력 보고 및 STOP→HALT/양쪽 취소·정지래치 응답 성공. 실제 구동/물리 정지는 사용자 관측이 없고 PHYSICAL_STOP=UNMEASURED이므로 확인 불가. 정상2종/불량 배출·구동 중 STOP 성공으로 기록하지 않음.
- 다음: 실제 벨트/슈트 비움 확인 후 VERIFYEMPTY→RESUME→CLEAR, 구동부 전원/기구 여유를 확인하고 HOME1 완료→HOME2 완료→HOME_READY1 확인 후 정상2종 시험. 사용자가 전체 시험표대로 직접 진행하며 에이전트는 명령 자동 송신·설정/코드 변경을 하지 않음.

## 실물 시험 진행 방식 변경 및 부팅 확인 — 2026-10-21 14:22 KST

- 사용자 최신 요청: 확인할 전체 순서/명령을한번에안내하고,직접진행하다안되는부분이나공동측정만함께진행함. 에이전트가각단계마다응답을강제대기하는방식은종료함. 자동명령/재업로드/코드·설정변경/Git승인으로확대하지않음.
- H01-02: 사용자가통합v0.1도움말및TOP/SIDE LOW=0·CONFIRMED_MS=33을제공함. 부팅/메시지수신확인성공. 실제물리무동작은미보고이고LOW=0을CLEAR=1로대신판정하지않음. 앞문구일부중복1회는원인미확정.
- [전체시험순서·명령](INT02_HARDWARE_TEST_GUIDE.md)을추가함. STATUS/비구동STOP/복구→HOME→정상2종→메인STOP→TOP/SIDE 전달시간측정→대표불량→보조STOP를안내함. MOVE2가정상MCP추가이송설정을바꾸므로측정후SET_MOVE2 2500복원을명시함.
- 미측정전달시간/불량매핑은예시를확정값으로쓰지않으며원본8초/각도/PWM을유지함. 명령은사용자실행용안내이고이번턴에에이전트가장치에전송한명령은0건임. 정상/불량/물리STOP성공은아직미보고.

## INT-02 실물 시험 세션 — 2026-10-21 14:03 KST / 시험0단계

사용자가 단계별 실물 시험을 요청했다. 세션 초기에는 소스 대조/전원 확인만 수행했고, 이후 명시 승인으로 H01-01 업로더의 포트 열기·리셋·기록/검증을 수행했다. 아직 HOME/START/TEST/STOP 등 애플리케이션 명령이나 외부전원 조작은 하지 않았다. 소스/설정 수정 및 Git 게시도 하지 않았다.

| 시험 ID | 목적·펌웨어/설정 | 실제 명령·Arduino 메시지 | 실제 관측·판정 | 후속/담당 |
| --- | --- | --- | --- | --- |
| H00-00 | 로컬 INT-02 v0.1의 핀/초기화·미정 설정을 문서와 대조 | 장치 명령 없음, 수신 메시지 없음 | 정적 대조 통과. 메인D2/3·보조D5/6·TOP22/SIDE24·S1=12/S2=13/가이드11. 원본/보고7·MFC관련19파일 및refs 동일. 실제 배선/장치 성공은 미판정 | 이성민: 실물 결선과 대조 필요 |
| H00-01 | 배선 접촉 전 현재 전원 연결 상태 확인 | 장치 명령 없음 | 14:06 KST 사용자 “방금 다 연결 했어”: USB·모터용·서보용 모두 연결. 성공은 연결 상태 확인에 한정하며 배선 안전/정지·구동은 확인 불가 | 다음 H00-02에서 전체 전원 분리 후 배선 확인 |
| H00-02 | 배선 확인 전 전원 분리 안내 이력 | 명령 송신 없음 | 최초 전체 분리 요청 이후, 배선 육안 확인만 하면 전체 분리가 선행 필수는 아니라고 정정함. 실제 전체 분리 실행은 미보고 | 배선 변경 때는 모든 전원 차단. 이후 비구동 업로드 전에는 모터/서보 외부 전원 분리 필요 |
| H00-03 | 센서/서보/컨베이어 전원 구분 | 명령 송신 없음 | 성공(사용자 확인): 센서2개는 Mega5V, 서보는 서보용 외부전원, 컨베이어는 컨베이어용 외부전원 | 기존 회로 유지 |
| H00-04 | 실제 회로 전체 확인 | 명령 송신 없음 | 성공(사용자 점검): “회로는 내가 다 확인했다고”라는 최신 확인을 수용함. 에이전트가 직접 계측/관측한 결과와 구분 | 회로 확인 질문을 반복하지 않고 비구동 업로드 준비로 진행 |
| H01-00 | 업로드 전 비구동·포트 단독 사용 준비 | 사용자 “준비완료 업로드 진행해” | 성공(사용자 준비완료 보고). 모터/서보 전원 분리·USB유지 및 MFC/시리얼도구 종료를 안내한 뒤 승인받음. 실제 전원은 사용자 관측 근거 | 회로/전원 재질문 없이 승인된 업로드로 진행 |
| H01-01 | INT-02 v0.1 / COM4 Mega 실제 기록 | 업로더 signature1E9801, 53292 bytes flash verified, 종료0 | 성공 — 업로드·기록 검증. 런타임/물리 구동 성공은 아님 | 원본 유지, 다음 부팅 메시지 사용자 확인 |
| H01-02 | 비구동 부팅 메시지 확인 | 사용자 로그: MAIN_AUX_INTEGRATION v0.1, TOP/SIDE LOW=0·CONFIRMED_MS=33 | 성공 — 런타임 도움말/센서보고 수신 확인. 물리무동작·CLEAR/STATUS는 미보고. 첫줄 일부중복은 원인미확정 | 전체 시험표 제공, 이후 결과만 보고받음 |


### H01-01 — 통합 펌웨어 실제 업로드 성공 / 2026-10-21 14:16 KST

- 사용자 승인: “준비완료 업로드 진행해”. 앞서 안내한 모터·서보 외부전원 분리/USB유지 및 MFC·시리얼모니터 종료 준비에 대한 완료 보고로 기록한다. 에이전트가 외부전원을 조작하거나 물리 상태를 관측한 것은 아니다.
- 현재 포트: 읽기 전용 장치 조회 Arduino Mega2560 COM4/OK. ManufacturingHMI 실행 프로세스는 조회되지 않았다. 기존 통합/원본10파일 SHA-256이 시험 시작 스냅샷과 일치했다. 코드/설정/MFC·원본 수정 없음.
- 실제 명령: 기존 compile.ps1로 arduino:avr:mega 재컴파일 후 `arduino-cli upload --fqbn arduino:avr:mega --port COM4 --input-file <로컬빌드>/main_aux_sorting.ino.hex --verify --verbose <통합스케치>` 실행. 일반 HEX만 기록했으며 부트로더 굽기는 하지 않았다. 업로더의 포트 열기/리셋/기록/검증만 승인 범위에서 실행했다.
- 컴파일: Flash53,292 bytes / 전역SRAM6,172 bytes·잔여2,020 bytes, 기존 메모리 여유 경고 유지. 기존 모의47/96그룹을 이번에 재실행한 것은 아니다.
- 업로더 실제 출력: `Device signature = 1E 98 01 (ATmega2560)`, `Writing 53292 bytes to flash`, `53292 bytes of flash verified`, `Avrdude done.`, `New upload port: COM4 (serial)`, 종료코드0. **판정: 업로드·플래시 기록 검증 성공.**
- Arduino 런타임 메시지/실제 모터·서보·제품 동작: 아직 관측 없음. 업로드 검증을 정상 부팅/출력0/물리정지 성공으로 확대하지 않는다. HOME/START/TEST/STOP/STATUS/LINK_STATUS 등 애플리케이션 명령은 아직0건이다.
- 다음 H01-02: 구동부 전원을 분리한 상태를 유지하고 사용자가 Arduino 시리얼모니터 COM4/115200/Newline을 열어 부팅 메시지와 의도치 않은 동작 유무를 보고할 차례다. 에이전트가 시리얼모니터/COM을 다시 열거나 명령을 자동 전송하지 않는다.
- 정상카메라/MCP/불량분류/STOP 실물 시험은 모두 미실행. Git stage/commit/push/PR/merge 없음. 업로드 로그/HEX 해시는 Git 제외 로컬 검증 폴더에 보존한다.

코드 기준: TOP670/SIDE900/MCP추가2500ms·PWM128·FILTER5ms, 보조중앙5/좌60/우160·±192·8초 유지. TOP/SIDE 전달시간0=UNSET, 불량3종 매핑-1=UNSET. Mega Servo 첫Timer5 그룹과 모터Timer3/4의 정적 충돌은 확인되지 않았으나 실제 파형·전원은 미측정이다. 코드/부팅 설정의 초기화는 실제 물리 정지 확인이 아니다.

최신 사용자 확인: 센서2개는 Mega5V, 서보/모터는 각 외부전원을 사용하며 실제 회로 전체를 점검했다고 보고했다. 회로 점검은 사용자 확인 완료로 수용한다. 기구 실제 정지/간섭·전원 차단 동작·MFC 포트 점유·업로드/구동은 별도 시험 항목이다. 과거COM4나 과거 전원 구성을 현재 상태로 추정하지 않는다. 이후 배선을 바꿔야 하면 USB와 외부 전원 모두 차단한 상태에서 작업자가 직접 확인한다.

모의47그룹/기존96그룹과 실물 결과를 구분한다. 최신 H01-01에서 업로드/기록검증1건 성공을 확인했다. 정상2종·대표불량·STOP 실물 결과는 아직0건이다. 문제 발견 시 원인/최소 수정안을 보고하고 승인 전 코드를 바꾸지 않는다. 본 세션의 실제 결과는 이 표에 누적하며 이후 준비/미실행 기록과 구분한다.

## INT-02 메인·보조 한 Mega 연결 — 2026-10-21 12:32 KST

**구현·장비 없는 검증 완료 / 실제 장비 시험 미실행 / 로컬 미커밋.** 사용자 요청에 따라 기존 메인 정상 경로와 조민경 보조 원본을 수정하지 않고, 같은 Mega에서 기존 함수를 호출하는 통합층을 추가했다. b9f61ba의 기존 codex/integration-main-mega 폴더를 그대로 사용했으며 새 브랜치·Git 게시·포트 연결·업로드는 하지 않았다. [전체 검토 및 조민경 전달 보고](MAIN_AUX_INTEGRATION_REVIEW_20261021.md).

### 실제 변경 파일 전체와 이유

| 구분 | 파일 | 이유 |
| --- | --- | --- |
| 신규 | arduino/integration/main_aux_sorting/main_aux_sorting.ino | 전역 setup/loop 각1개 |
| 신규 | arduino/integration/main_aux_sorting/MainAuxController.h | 통합 진입 함수 선언 |
| 신규 | arduino/integration/main_aux_sorting/MainAuxController.cpp | 원본 직접 참조·메인 전달 하위상태·공통Serial·양쪽취소/비움 연결 |
| 신규 | arduino/integration/main_aux_sorting/Settings.h | TOP/SIDE 시간과 불량3종 경로를 미정으로 분리 |
| 신규 | arduino/integration/main_aux_sorting/compile.ps1 | 원본 상대 include 경로를 보완하는 컴파일 전용 helper |
| 신규 | arduino/integration/main_aux_sorting/README.md | 핀/설정·명령·복구·빌드와 실물 전제 |
| 신규 | tests/integration/main_aux_sorting/test.cpp | 실제 연결 경로47개 모의 검증 |
| 신규 | tests/integration/main_aux_sorting/README.md | 시험 재현과 물리 검증 한계 |
| 신규 | docs/MAIN_AUX_INTEGRATION_REVIEW_20261021.md | 원본 대비 검토·조민경 공유 보고 |
| 수정 | docs/INTEGRATION_CHANGELOG.md | 이 파일별 변경/차이/검증 기록 |
| 수정 | docs/INTEGRATION_FOLLOWUPS.md | 연결 완료와 남은 실물/AI/UI/저장 구분 |
| 수정 | docs/DECISIONS.md | D59: 승인한 원본 보존/한Mega 연결 및 미정 정책 |
| 수정 | PROJECT_STATUS.md | 이번 로컬 구현·시험·문제·다음 작업 |
| 수정 | docs/HANDOFF.md | 최신 읽기 순서·미게시 경계 |

개인 이력 폴더의 PROJECT_STATUS.md와 docs/HANDOFF.md에는 위 작업 위치와 현재 결과만 추가했다. 이전 문서 내용은 보존했다. 기존 main/feature·MFC·YOLO/OpenCV·서버 소스·원래 팀 폴더23개 미커밋 파일은 변경하지 않았다.

### 원본 재사용과 원본 대비 동작 차이

- **조민경 원본 수정 없음 / 메인 원본 수정 없음.** 원본 .ino를 각각 이름 공간 안에 직접 include한다. 알고리즘을 복사해 다른 함수로 재작성하지 않았다. 원본 메인/보조4파일과 두 WORK_REPORT 총7파일의 SHA-256이 시작 전과 같다.
- 메인 serviceControl/serviceAxes/검사·회차·정상 S1/S2·requestMove/기존 제한을 그대로 사용한다. TOP670/SIDE900/MCP추가2500ms, PWM128, FILTER5ms, S1 D12 180→0 / S2 D13 0→180·220 명령속도를 유지한다.
- 보조 auxLoadTestedConfiguration/Prepare/IsPrepared/Start/Update/IsDone/IsReady/ConfirmEmpty/Cancel 및 기존 mainAux bridge를 그대로 사용한다. D5/D6/D11·5/60/160°·불량-192/HOLD+192·실제 출력부터8초·속도60·안정화400ms·역전 공백/취소 알고리즘을 유지한다.
- 초기화는 메인setup→보조setup이다. D10 LOW와 D11은 별개이며 메인의 D5/D6 초기화 후 보조가 담당한다. 부팅 시 모터0·서보 미attach다. 동일115200 Serial.begin 초기화2회는 원본대로 유지하되 RX/TX는 통합층 하나다.
- 원본 loop 대신 공통 RX를 사용하고 일반 메인 명령은 기존 parser로 전달한다. 보조 parser의 resume만 내부에서 재사용한다. 독립 apistart/mainhandoff/autoroute를 외부에 공개하지 않는다. 로그 내용/큐는 유지하고 완전한 줄 단위로 공유 전송한다. 양쪽 단독 도움말 대신 통합 도움말을 출력한다.
- 전체 FSM 주인은 메인이다. 기존 WAIT_AUX_READY/TRANSFER_AUX/WAIT_CLEAR 아래 전달 하위상태를 두며 session/passage/route를 동결·대조한다. 보조가 다음 제품을 허용하지 않는다.
- 설정 미정→가이드 준비→준비 확인→보조 시작 요청1회→실제 보조 PWM 확인→기존 메인 출발→출발점별 전달→보조 시간 종료→작업자 비움 확인 순서다. 외부/TEST AUX_READY 및 단일 SET_TRANSFER는 차단한다.
- 보조가 WAIT_OUTPUT에서 예약만 가진 동안 메인을 방출하지 않는다. 원본8초는 보조 PWM 적용부터이며 메인 전달시간을 포함한다. 제품 도착 후 남은 시간이 충분한지 실측해야 한다. 8초를 도착 시 재시작하지 않았다.
- MAIN_SEQUENCE_DONE/WAIT_CLEAR은 메인 구간 종료다. 보조 종료·VERIFYEMPTY 전에는 CLEAR/다음 START를 막는다. 시간 종료를 실제 배출/비움 센서 확인으로 기록하지 않는다.
- STOP/!/BENCH/DETACH와 메인 FAULT는 양쪽 출력/예약/서보 명령 변화를 취소한다. DETACH는 신호3개도 해제한다. 기존 FAULT를 STOP으로 낮추지 않는다. 보조 준비·기동 실패/출력 중단·상태 불일치도 메인 FAULT로 변환한다. 원본 보조 실패 getter가 없어 내부 phase 스냅샷은 읽지만 알고리즘은 수정하지 않는다.
- 메인 구간이 끝난 뒤 보조가 처리 중이어도 추가 TOP 감지·LIVE heartbeat·부분 입력 제한을 유지한다. 취소 이후 작업자 확인→VERIFYEMPTY→RESUME→CLEAR→새 START가 필요하며 어떤 해제 명령도 자동 구동하지 않는다.

### 명령·미정 설정

새 명령: SET_TRANSFER_TOP ms, SET_TRANSFER_SIDE ms, MAP 불량코드 LEFT|RIGHT|END|UNSET, LINK_STATUS, VERIFYEMPTY. 전달시간0=UNSET/최대5000ms이며 불량3코드 매핑은 모두UNSET이다. HOLD는 원본 AUX_HOLD만 고정 재사용한다. Settings.h와 RAM 벤치 설정을 구분한다. 기존 LABEL_POLICY/CHOOSE는 명시 벤치 선택이며 팀 최종 정책이 아니다. [전체 명령/시퀀스](../arduino/integration/main_aux_sorting/README.md).

### 실제 실행한 검증

| 검증 | 결과 | 물리 검증 여부 |
| --- | --- | --- |
| Mega 컴파일 | CLI / AVR1.8.8 / Servo1.3.0, Flash53,292 bytes(20%), SRAM6,172 bytes(75%), 잔여2,020 bytes | 업로드 없음. 메모리 여유 경고·최대 스택/장시간 안정성 미검증 |
| 통합 모의 | 최종47그룹 통과 | 실제 통합cpp+원본2개, FakeSerial/핀/PWM/Servo 스텁 |
| 기존 메인 회귀 | 원본96그룹 재컴파일·통과 | 단독 회귀와 통합 정상2경로를 구분 |
| 핀/타이머 | Servo1.3.0 Mega의 첫Timer5 그룹3개와 모터Timer3/4 정적 충돌 없음 | 실제 파형/전원 부하 미측정 |
| 보존 | 원본/작업보고7파일, MFC관련19파일, 원래 팀23파일 모두 동일. HEAD/refs 동일 | 파일 해시/읽기 전용 Git 대조 |

47그룹에는 정상 카메라/S1·MCP2500/S2, 보조 무동작 회귀, 미정/출발점 분리, 불량/HOLD, 준비/실출력/종료·비움, 대기 예약 중 STOP·기동 시간초과·가이드 실패·상태 불일치, 전체 취소/복구·추가 TOP·LIVE·오래된 결과/회차·즉시!·UART정체/줄 무결성·시계순환이 포함된다. [시험 재현·범위](../tests/integration/main_aux_sorting/README.md).

초기 기본 Arduino 빌드는 임시 복사 경로 때문에 원본 include를 못 찾았다. include 경로를 명시한 compile.ps1로 보완하고 helper 자체로 최종 성공을 확인했다. 일반 IDE 기본 검증/단일 폴더 복사로 빌드된다고 주장하지 않는다. 초기 모의 fixture의 샘플링 시작 시각 오차는 fixture에서 바로잡았으며 기존 알고리즘/실물 지연은 바꾸지 않았다.

### 미실행·담당 확인 요청

- 실물 COM열기·업로드·전원·모터/서보·제품 분류 시험0건. 새 통합본 정상2종 물리 회귀와 불량/HOLD/STOP/복구는 사용자 시험 시작 후 확인해야 한다.
- 이성민·조민경: 실제 D11/배선·가이드 각도/방향·전원/GND·슈트 전달을 대조하고 TOP/SIDE→보조 시간을 따로 측정해야 함. 보조8초 안에 실제 수거가 가능한지도 확인해야 함.
- 조민경: 원본 함수/bridge 호출 순서, 초기화/공통 Serial 차이, 준비·출력 확인·취소/비움·명시 복구를 검토해야 함. 원본 내부 변경 필요 시 사용자 승인 전 수정하면 안 됨.
- 사용자/팀: 불량3종 경로 매핑·MCP TOP 불량 후 SIDE·혼합 불량 우선순위·비움 운영은 미정 유지. AI/MFC 결과 반환·새 LINK 상태 UI·저장/증거 연결은 다음 통합 범위임.
- 이번 구현은 한 제품 TEST 판정 연결본이며 연속 무인 AUTO/실물 수거/DB 완료가 아님. 커밋·푸시·PR·병합하지 않음. 아래 INT-01은 별도 당시 이력이다.
