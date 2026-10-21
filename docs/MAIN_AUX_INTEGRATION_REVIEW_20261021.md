# INT-02 메인·보조 한 Mega 연결 검토 및 조민경 전달 보고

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

## 조민경 공유 — INT-02 실물 시험 세션 — 2026-10-21 14:03 KST / 시험0단계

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

## 현재 작업 범위

사용자 요청에 따라 기존 메인 정상 2종 코드와 조민경 보조 4파일을 보존하고, 별도 통합 스케치와 연결층만 추가한다. 기존 `codex/integration-main-mega`의 MFC 인계 커밋 `b9f61ba`를 기준으로 작업하며 기존 main/feature/Git 참조는 바꾸지 않는다. 커밋·푸시·PR·병합·업로드·실물 구동은 이번 범위가 아니다.

**구현·장비 없는 검증 완료, 실물 시험 미실행.** Mega 컴파일 및 통합47그룹·기존 메인96그룹을 통과했다. 이번 결과는 로컬 미커밋이며 GitHub에 게시하지 않았다. 실물 분류 완료 보고가 아니다.

## 1. 소스에서 확인한 경계

| 항목 | 실제 소스 | 통합 방법 |
| --- | --- | --- |
| 메인 | `arduino/bench/main_sorting_test/main_sorting_test.ino` v1.4 | 원문을 이름 공간 안에서 직접 포함. 센서·검사·정상 S1/S2·회차·기한 함수 재사용 |
| 보조 | `sorting/bench/aux_sensorless_main_bridge_D11/` | 원문을 별도 이름 공간 안에서 직접 포함. 알고리즘 복사/이름 일괄 변경 없이 기존 API/bridge 호출 |
| 진입점 | 각 원본에 setup/loop 존재 | 전역 setup/loop만 통합 .ino에 둠. 원본 setup은 초기화 helper로 호출하고 원본 loop는 호출하지 않음 |
| Serial | 두 원본이 각각 RX/로그를 가짐 | 원본 메인의 파서 함수를 한 RX 입구에서 사용. 보조 parser는 명시 resume만 내부 호출. TX는 원본 큐를 완전한 줄 단위로 공유 |
| 상태 머신 | 메인은 WAIT_AUX_READY/TRANSFER_AUX/WAIT_CLEAR, 보조는 자기 장치 API phase | 메인의 해당 상태 아래 전달 하위상태를 추가. 보조가 다음 제품/전체 공정 완료를 결정하지 않음 |
| 실패 | 보조 공개 API는 취소/완료/준비 bool이며 상세 실패 getter가 없음 | 원본 내부 상태를 읽는 연결층에서 실패 단계를 메인 FAULT 사유로 변환. 원본 취소 로직 변경 없음 |
| 비움 | auxConfirmEmpty와 verifyempty가 작업자 확인을 요구 | VERIFYEMPTY로 호출, 취소 후 RESUME/CLEAR 별도. 타이머 자동 확인 금지 |

## 2. 핀·전원·타이머 검토

| 장치 | 소스 핀 | 검토 |
| --- | --- | --- |
| 메인 모터 | D2/D3 | 원본 유지. Mega Timer3 B/C |
| 보조 모터 | D5/D6 | 조민경 원본 유지. Mega Timer3 A/Timer4 A |
| TOP/SIDE | D22/D24, LOW | 메인 원본 유지 |
| S1/S2 | D12/D13 | 메인 원본 유지 |
| 보조 가이드 | D11 | 조민경 제출값 유지. 실제 Mega 결선은 실물 확인 필요 |
| 메인 unused 초기화 | D5/D6/D10 LOW | 메인 setup을 먼저 호출한 뒤 보조 setup에서 D5/D6/D11을 맡음. D10과 D11은 별개이며 주기적으로 D5/D6을 덮지 않음 |

기존 설치 Servo 1.3.0의 Mega 타이머 순서는 Timer5→1→3→4이며 타이머당12채널이다. 이번 3개 Servo 객체는 첫 Timer5 그룹에 해당하므로 현재 모터 PWM D2/D3/D5/D6과 정적 충돌은 확인되지 않았다. 추가 Servo/라이브러리가 생기면 재검토해야 한다. 실제 PWM·서보 파형·전원 부하를 계측한 것은 아니다.

전원은 기존 사용자 구성(모터용 외부5V3A, 서보용 외부5V3A, Mega와 공통 GND)을 전제로 한다. 충분한 전류·정격·극성·결선 일치는 아직 실물 확인 대상이며 이번 작업에서 전원을 조작하지 않는다.

## 3. 유지할 설정과 미정 값

- 메인 TOP670/SIDE900/S2추가2500ms·PWM128·S1 180→0/D12·S2 0→180/D13·필터5ms 등 원본 상수를 변경하지 않음.
- 보조 D5/D6/D11·중앙5°/좌60°/우160°·불량-192/HOLD+192·8초·속도명령60·준비400ms·역전 공백1초 등 원본 설정/알고리즘을 변경하지 않음.
- TOP 출발 전달시간과 SIDE 출발 전달시간은 별도 값으로 기본0=UNSET. 실제 측정 전 자동 방출하지 않음.
- 라벨/핀/렌즈 불량의 LEFT/RIGHT/END 매핑은 기본UNSET. MAP 명령은 RAM 벤치 선택이며 팀 최종 매핑으로 기록하지 않음. HOLD의 기존 AUX_HOLD만 고정 재사용.
- LABEL_POLICY/CHOOSE의 기존 명시 벤치 선택은 유지. 검사 생략·복수 불량 우선순위를 자동 확정하지 않음.

## 4. 추가하는 연결 흐름

메인 검사 위치 정지/TEST 판정 → 메인 WAIT_AUX_READY → 출발 위치·시간·매핑 확인 → 기존 mainAuxOnClassified/auxPrepare → 준비 확인 → 기존 mainAuxOnHandoffEvent/auxStart → 실제 보조 PWM 출력 확인 → 출발 위치별 시간을 동결하고 기존 메인 auxiliaryReady/requestMove → 실제 메인 PWM 시작 기준 전달 → 메인 WAIT_CLEAR에서 보조 모터 종료까지 입력 금지 → 작업자 VERIFYEMPTY → CLEAR → 새 START.

보조8초 시계는 원본대로 보조 PWM 실제 적용부터 계산한다. 보조 시작 요청이 수락됐다는 사실만으로 메인을 방출하지 않고 보조 출력/예약 상태를 확인한다. 메인의 기존 재시작 공백1초도 유지한다. 전달 시간 상한5초는 원본 SET_TRANSFER 상한을 유지하며, 실제 위치 도달/제품 전달 증거와 구분한다.

원본 메인이 출력하는 MAIN_SEQUENCE_DONE은 메인 구간 종료다. 보조 제품은 별도 LINK_STATUS와 WAIT_OPERATOR_EMPTY를 확인해야 하며 기존 WAIT_CLEAR를 전체 자동 배출 완료로 해석하면 안 된다. 다음 START/CLEAR 허용은 통합 메인에서 제한한다.

## 5. 원본과 달라지는 연결 동작

- STOP/FAULT는 메인 정지 후 원본 보조 cancel을 호출하여 양쪽 예약을 취소한다. DETACH는 보조 stopAll(true)도 호출한다.
- 보조 완료/취소 후 작업자 비움 확인 없이 CLEAR/새 START를 허용하지 않는다. 취소 후 RESUME도 별도로 필요하다.
- 외부/TEST AUX_READY와 하나의 SET_TRANSFER는 통합본에서 거부한다. 같은 Mega 내부 준비 확인 및 두 출발 시간으로 대체한다. 원본 단독 스케치 명령은 그대로 보존된다.
- 원본 두 RX loop는 사용하지 않고 공통 RX를 둔다. 부분/과대 입력과 즉시 ! 정지, 메인 상태별 명령은 유지한다.
- 양쪽 로그 링/내용은 유지하되 공통 TX가 줄을 섞지 않게 전송한다. 단독 모드의 모순된 부팅 도움말은 버리고 통합 도움말로 대체한다.
- 각 원본 setup 안의 동일115200 Serial.begin은 초기화 때 순서대로 실행된다. 이후 RX/TX 소유자는 통합층 하나다.
- 보조 예제의 mainhandoff/apistart/수동 autoroute 명령을 통합 RX로 공개하지 않는다. 실제 출발은 메인 회차와 내부 준비를 대조한 후 발생한다.
- 원본 메인 WAIT_CLEAR 이후 보조가 처리 중인 동안에도 추가 TOP 감지·LIVE heartbeat·부분 입력 실패를 검사한다. 보조 상태가 예상 단계와 다르면 전체 FAULT로 취소한다.
- 기존 FAULT에 STOP을 입력해도 FAULT 래치를 유지한다. 취소 이후 VERIFYEMPTY→RESUME→CLEAR가 필요하며 자동 구동하지 않는다.

## 6. 빌드 방식

원본 .ino 직접 포함은 Arduino가 .cpp를 임시 빌드 폴더에 복사하기 때문에 단순 IDE 기본 빌드에서 상대 경로를 찾지 못한다. 원본을 복제하거나 전역 라이브러리/설정을 바꾸는 대신 스케치의 `compile.ps1`에서 원래 스케치 include 경로만 추가한다. 설치된 CLI/AVR/Servo를 사용하며 전체 저장소와 공백 없는 경로가 필요하다. 이 스크립트는 컴파일만 하고 포트 선택·업로드를 하지 않는다. PowerShell→CLI 경로 인자 실패를 보완한 뒤 해당 스크립트 자체로 최종 빌드를 확인했다.

## 7. 검증·조민경 검토 항목

| 구분 | 실제 결과 | 한계 |
| --- | --- | --- |
| Mega 실대상 컴파일 | arduino:avr 1.8.8 / Servo1.3.0, Flash53,292 bytes(20%), 전역SRAM6,172 bytes(75%), 잔여2,020 bytes | 메모리 여유 경고 있음. 스택 최대치·실시간성·내구성 검증은 아님 |
| 새 통합 호스트 | 47그룹 통과 | 실제 통합cpp+원본2개, 센서/PWM/Servo/Serial 스텁 |
| 기존 메인 회귀 | 원래 시험96그룹 재컴파일·통과 | 단독 시험. 통합 정상2종도 새47그룹에서 별도 확인 |
| 보존 대조 | 메인/보조 원본5파일 및 두 담당 WORK_REPORT까지7파일 SHA-256 동일, MFC 관련19파일 동일 | 담당자 원본 수정0 |
| 기존 팀 작업물/Git | 기존 미커밋23파일 해시·상태/HEAD 동일, 통합 HEAD·전체refs 동일 | stage/commit/push/PR/merge 없음 |
| 실제 장비 | 이번 실행0 | COM 연결·업로드·전원·모터·서보·제품 분류 모두 미실행 |

정상 카메라 TOP670ms/S1 및 정상 MCP TOP670ms→SIDE900ms→추가2500ms/S2를 새 통합 경로에서도 확인했다. 정상 경로의 보조 모터 출력/D11 attach가 없음을 확인했다. 기존 실물 성공은 과거 사용자 결과이며 새 통합본 실물 성공으로 바꾸지 않는다.

추가 시험은 미정 설정 시 무출력, TOP/SIDE 분리, 대표 불량/HOLD, 준비/실제 출력/전달 순서, 보조8초와 비움 확인 구분, 예약 중 STOP, 가이드/기동 실패·시간 초과·상태 불일치, 전체 취소·복구, 추가 투입·LIVE heartbeat·회차·입력/로그·시계 순환을 포함한다. 초기 시험의 센서 샘플링 시점 오차는 fixture를 수정한 뒤 최종47개 모두 통과했다. [재현 방법과 한계](../tests/integration/main_aux_sorting/README.md).

## 8. 실제 변경 파일 전체

| 구분 | 파일 | 변경 이유 |
| --- | --- | --- |
| 신규 | arduino/integration/main_aux_sorting/main_aux_sorting.ino | 전역 setup/loop 단일화 |
| 신규 | arduino/integration/main_aux_sorting/MainAuxController.h | 진입 함수 선언 |
| 신규 | arduino/integration/main_aux_sorting/MainAuxController.cpp | 두 원본 직접 참조, 공통RX/TX·전달/취소/비움 연결 |
| 신규 | arduino/integration/main_aux_sorting/Settings.h | 미정 전달시간·경로를 분리 |
| 신규 | arduino/integration/main_aux_sorting/compile.ps1 | 원본 참조 경로를 전달하는 컴파일 전용 명령 |
| 신규 | arduino/integration/main_aux_sorting/README.md | 설정/명령/복구/빌드·실물 전제 |
| 신규 | tests/integration/main_aux_sorting/test.cpp | 실제 통합 경로47개 모의 시험 |
| 신규 | tests/integration/main_aux_sorting/README.md | 시험 재현·검증 한계 |
| 신규 | docs/MAIN_AUX_INTEGRATION_REVIEW_20261021.md | 이 검토·조민경 전달 보고 |
| 수정 | docs/INTEGRATION_CHANGELOG.md | INT-02 파일별 변경/원본과 차이/결과 |
| 수정 | docs/INTEGRATION_FOLLOWUPS.md | 이번 연결 구현과 남은 실물/AI/UI/저장 구분 |
| 수정 | docs/DECISIONS.md | 사용자 승인 연결 방식과 미정 정책 기록 |
| 수정 | PROJECT_STATUS.md | 현재 로컬 구현·시험·문제·다음 단계 |
| 수정 | docs/HANDOFF.md | 집에서 먼저 볼 최신 결과와 미게시 경계 |

별도로 개인 이력 폴더의 PROJECT_STATUS.md와 docs/HANDOFF.md에는 위 로컬 결과의 위치/상태만 추가했다. 기존 팀 원 폴더의23개 미커밋 작업물, 양승희 MFC 소스, 두 담당 원본/작업보고를 바꾸지 않았다. 실행 산출물/로컬 보존 해시는 Git 제외 임시 폴더에만 있다.

**조민경 원본 수정 없음. 메인 원본 수정 없음.** 로직을 별도 재작성/복사하지 않고 원문을 namespaced include로 직접 컴파일한다. 원본 함수 이름·알고리즘은 보존한다. 원본 loop의 Serial 소유권·연속 호출 대신 통합층이 필요한 함수만 호출한다는 실행 차이는 위1·4·5절과 다음 표에 명시했다.

## 9. 조민경 전달용 변경 요약 및 확인 요청

| 구분 | 전달 내용 |
| --- | --- |
| 그대로 사용하는 부분 | auxLoadTestedConfiguration, auxPrepare/IsPrepared/Start/Update/IsDone/IsReady/ConfirmEmpty/Cancel 및 mainAuxOnClassified/ReadyForHandoff/OnHandoffEvent/MotorFinished/OperatorConfirmedEmpty/EmergencyCancel. 각도·PWM·방향·8초·millis·예약/취소 알고리즘 유지 |
| 직접 호출하는 초기화 | 메인setup→보조setup. 초기 부팅 모터0·가이드 미attach. 동일 baud의 Serial.begin 두 초기화만 유지 |
| 새 연결의 차이 | 전체 공정은 메인 소유. 보조 준비 후 출력 확인→메인 이송. 보조 독립 시리얼 구동 명령은 노출하지 않음. 공통 STOP/FAULT가 양쪽 예약까지 취소 |
| 완료 의미 | 원본8초 DONE은 출력 종료이며 물리 수거/비움 성공이 아님. 다음 제품은 VERIFYEMPTY→CLEAR 전 금지 |
| 코드 검토 요청 | 직접 include/함수 호출 순서, bridge의 회차당1회 호출, 준비/취소/명시 복구·상태 불일치 처리 검토해야 함 |
| 실물 확인 요청 | 실제 D5/D6/D11, 가이드 중앙5/좌60/우160과 장착방향·간섭, 보조±192/8초 및 공통GND/전원 부하 대조해야 함 |
| 이성민과 공동 측정 | TOP·SIDE 출발별 전달시간, 보조 선구동 후 남은 이송시간, 슈트 전달/세 경로/HOLD·정상2종 회귀를 각각 시험해야 함 |
| 정책 결정 요청 | 불량3코드↔LEFT/RIGHT/END, MCP 라벨불량 후 측면 진행 여부, 복수 불량 대표 경로는 아직 미정임. 기존 explicit 벤치 선택을 공통 확정으로 읽으면 안 됨 |
| 변경 승인 경계 | 제품 도착 기준8초 재시작 등 보조 내부 변경이 필요하면 사유·파일·영향을 사용자에게 보고한 뒤 승인받아야 함 |

원본 SHA-256: 메인 `9552f2fefa6a64f246dbaa68d514fcad65d64f39225f75834293fdcde05d8491`, 보조 .ino `1f0cf8531e3f1ce09423c97a96bb107a93f9fc5b649401f57a3c27aefd643d91`. header·예제·원본 README도 시작 시 해시와 동일하다.

## 10. 남은 작업과 기술적 제한

1. 이성민·조민경: 결선/기구 대조 및 두 전달시간 실측, 실제 통합 정상2종/불량/HOLD/정지·복구 시험. 현재는 임의 시험값으로 자동 분류하지 않는다.
2. 보조8초는 제품 도착 전부터 흐른다. 메인 재시작 공백과 전달시간 때문에 수거까지 시간이 부족할 수 있다. 실제 측정 후 원본 설정 변경 필요 여부를 판단해야 한다.
3. 센서 없는 보조의 제품 위치·실제 수거·비움은 자동 증명하지 못한다. 현재 작업자 확인 절차가 남아 있으므로 연속 무인 AUTO 완료가 아니다.
4. Mega SRAM 잔여2,020 bytes 및 경고. 원본 변경 없이 이번 연결은 컴파일됐으나 실제 최악 스택/로그·인터럽트·반복 운전은 별도 확인해야 한다. 검증 전 장시간 안정성을 주장하지 않는다.
5. 직접 원본 참조 방식은 전체 저장소/원래 경로 의존성이 있다. 현재 검증된 빌드는 compile.ps1이며 일반 IDE 기본 검증/단일 폴더 배포는 지원하지 않는다.
6. MFC·TOP/SIDE·API/DB 담당: 새 LINK 상태 표시·미정 설정/작업자 비움·TEST 대체 실검사·회차/기한·저장 의미를 다음 통합에서 맞춰야 한다. 이번에는 타 담당 소스를 수정하지 않았다.
