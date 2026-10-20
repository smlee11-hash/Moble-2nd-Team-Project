# ManufacturingHMI Hybrid V4 소스 안내

사용자 제공 `ManufacturingHMI_개발현황_및_인수인계_2026-10-20.md`를 기준으로 갱신했다. 현재 버전은 **Navy × Light Industrial HMI — Hybrid V4**이며 HTML은 디자인 참고, 실행 프로그램은 C++ MFC Windows 앱이다.

진입점은 `ManufacturingHMI.sln`이다. Visual Studio 2022·MSVC v143용 MFC/ATL·Windows SDK로 Debug/Release x64를 빌드한다. 프로젝트는 C++17·Unicode·UTF-8을 사용한다. 실행 명령과 인수인계의 빌드·검증 기록은 [README.md](README.md)를 참고한다.

## 현재 화면

기본 실행은 장비 연동 전 UI다. 초기 장비·서버·카메라 연결 및 확정 검사·수량·저장 상태를 성공으로 채우지 않는다. `CDataManager(true)`는 명시적인 모의 시험용 fixture이며 기본 앱은 이를 사용하지 않는다.

제목 표시줄이 있는 최대화 창으로 시작하며 별도 테두리 없는 전체화면은 미구현이다. FHD를 기준으로 하고 최소 창 크기는 1280×800이다. 기존 5메뉴·정지 검사 이미지 중심 시안에서 두 메뉴·3채널 실시간 공유 영상 표시와 별도의 최근 확정 검사로 개편했다.

| 영역 | 현재 코드 |
| --- | --- |
| 공통 | 작업/표시 품종·시각, 2개 메뉴, 설비/공정/Arduino/카메라/서버 상태, 자동 시작·운전 정지·웹 이력 |
| 운전 화면 | TOP/LEFT/RIGHT 공유 영상과 검출 표시, 최근 확정 검사·누락 핀·분류 목표/MCU 수락, 서버 수량, 운전 준비/오류·출력·측면 위치 추정, PC 이미지/서버 전송/DB 저장 상태 |
| 점검·설정 | 실제 DOS 장치명 기반 COM 목록, Baud Rate, 서버 URL, 카메라 연결 상태, 표시용 품종 선택, 수동 점검 하위 Dialog |
| 수동 점검 | 모드 요청, 메인 정방향/정지, 보조 정/역/정지, 번호별 서보 시험, 요청·ACK·후속 상태 구분 |

`웹 이력`은 점검·설정의 HTTP(S) 기본 주소를 브라우저로 연다. 기본 개발 주소 `http://127.0.0.1:5000`은 연결 확인이나 서버 배포 설정이 아니다.

## 읽을 때 주의할 동작

- 실제 USB Serial·HTTP 전송 어댑터는 미구현 오류를 반환한다. 연결/테스트 버튼은 성공한 가상 연결을 생성하지 않는다. 실제 명령도 기본 상태에서 차단된다.
- 카메라는 촬영 담당 모듈이 공유하는 인코딩 프레임을 UI 스레드에서 받도록 경계를 마련했다. 앱이 직접 장치를 열거나 실제 스트림을 수집하는 구현은 없다.
- 실시간 프레임/오버레이와 확정 검사·집계는 별개다. 공유 프레임만으로 생산 수량·저장 검사·분류 명령을 갱신하지 않는다.
- MCP는 TOP·LEFT·RIGHT 필수 정보를 확인하며 카메라 모듈의 측면은 N/A다. 미검사를 정상으로 바꾸지 않는다.
- 명령 요청, ACK 수락, 출력 상태와 물리 완료를 구분한다. 단절 시 마지막 상태를 정지로 바꾸지 않는다. 출력 보고·타이머만으로 실제 정지·배출·상자 수거 성공을 보장하지 않는다.
- 화면의 운전 정지는 소프트웨어 요청이며 물리적 비상정지 회로와 다르다. 최종 출력 허용·전체 공정 전이는 MCU 책임이다.
- 표시용 품종은 실제 작업/적용 레시피와 별개다. COM 소유자·통신 형식·API/DB 의미는 공통 합의 후 연결해야 한다.

## 프레임·확정 결과·저장 상태

`CameraFrameSnapshot`은 채널·순번·로컬 수신 tick·연결/시연 여부·처리 상태·불변 JPEG/PNG 공유 버퍼·원본 이미지 좌표 오버레이를 가진다. `CHmiLiveView`는 실시간 표시용이며 기존 `CHmiInspectionView`의 검사 ID별 정지 이미지와 구분한다.

`PublishCameraFrame()`은 UI 스레드에서 프레임만 갱신한다. 미지 채널·역순·잘못된 기본 메타데이터를 거부하고 단절 시 버퍼를 제거한다. 오래된 프레임이나 디코딩 실패를 정상 수신으로 표시하지 않는다. 약 2초 신선도는 UI 초기 기준이며 합의된 장비 인터록·네트워크 기한이 아니다. 수신 작업 스레드는 UI 소유 데이터를 직접 동시에 변경하지 않아야 한다.

`LastConfirmedInspection()`은 최근 유효한 확정 PASS/DEFECT/HOLD를 선택한다. 현재 MCU 진행 중 검사 ID와 구분하고, 필수 방향 결과가 누락되거나 모순되면 정상으로 승격하지 않는다. 내부의 `NOT_APPLICABLE`이나 캡처 오류에 대한 명시적 최종 HOLD 표시를 팀 전체의 최종 상태/오류 정책으로 간주하지 않는다.

`missingPinsReceived`는 누락 핀 미수신과 검증된 빈 목록을, `productionReceived`는 집계 미수신과 실제 0을 구분한다. 수량은 서버 스냅샷이며 프레임·화면 갱신 횟수로 증가시키지 않는다. `localImageSaveState`·`serverTransferState`·`databaseSaveState`·`storageReceiptId`를 각각 표시하며 영상 표시나 ACK만으로 저장 완료를 만들지 않는다.

## 명령·드롭다운 수정

`CCommandManager`의 SENT·ACK_ACCEPTED·STATUS_RECEIVED·REJECTED·OUTCOME_UNKNOWN은 시연용 생명주기이며 실제 Serial에 연결되지 않았다. AUTO/검사 중 수동 점검 차단, 보조 방향 변경 전 정지, 서보 시험 전 양쪽 벨트 정지 등을 확인하되 최종 허용은 Arduino 책임이다. 품질 경고와 설비 FAULT, 경고 확인과 문제 해결은 별개다.

약 100ms 주기 `Refresh()`가 드롭다운의 임시 강조값을 저장값으로 되돌리던 문제를 수정했다. 기존 `CJobRecipeDlg`는 열린 목록을 주기 갱신으로 덮어쓰지 않고 `CBN_SELENDOK`에서 후보를 확정하며 `CBN_SELENDCANCEL`에서 이전 값을 복원한다. 최신 검사 구성 보기도 확정/취소 원칙을 유지한다. 표시용 선택·레시피 후보와 실제 적용 완료를 구분한다.

## 파일 위치

아래 경로는 `mfc/`를 기준으로 한다.

| 파일/폴더 | 역할 |
| --- | --- |
| `ManufacturingHMI/ManufacturingHMIDlg.cpp` | 실제 리소스 컨트롤 연결, 두 페이지 생성/전환, 공통 상태·배치·시작/정지·브라우저 실행 |
| `ManufacturingHMI/ManufacturingHMI.rc`, `resource.h` | 메인·하위 Dialog와 컨트롤 ID |
| `ManufacturingHMI/Dialogs/CMonitoringDlg.cpp` | 공유 영상·확정 검사·수량·저장/설비 표시 |
| `ManufacturingHMI/Dialogs/CConfigDlg.cpp` | 통신/카메라·표시용 품종, 수동 점검 호스트 |
| `ManufacturingHMI/Dialogs/CManualDlg.cpp` | 수동 버튼·명령 단계·UI 허용 조건 |
| `ManufacturingHMI/Dialogs/HmiTheme.*` | 공통 컨트롤·색상·정지 이미지/공유 영상 그리기 |
| `ManufacturingHMI/Core/` | 공유 상태, 명령 처리, 검사/프레임/품종 표시 경계 |
| `ManufacturingHMI/Models/` | 장비/검사/카메라/작업/품질 모델 |
| `ManufacturingHMI/Communication/` | Serial 프레이머와 실제 미구현 Serial/HTTP 경계 |

메인 공통 영역은 `.rc` 선언과 `SubclassDlgItem()`으로 연결한다. 하위 화면은 기존 Dialog를 호스트로 쓰고 `Build()`에서 컨트롤을 한 번 생성하며 `Refresh()`로 값·활성 상태를 갱신한다. 리소스 편집기에서 비어 보이는 하위 호스트에 컨트롤을 중복 추가하지 않는다. 리소스 DLU와 실행 좌표를 구분하고 `$(ProjectDir)` 포함 경로를 유지한다. 불필요한 `afxcontrolbars.h` 추가는 기존 `CCommandManager` 이름 충돌 이력에 유의한다.

기존 `CAlarmDlg`, `CJobRecipeDlg`, `CCameraPreviewDlg`와 리소스는 보존했지만 현재 메인 메뉴에서 생성/연결하지 않는다. 기존 5개 메뉴와 별도 카메라 창이 현재 진입점에서 모두 열린다는 이전 설명은 적용하지 않는다.

서보 버튼 1~4는 로컬 시험 UI다. 인수인계의 4서보·측면 시간 추정·Pi 촬영 방향과 팀 문서의 총3서보 우선안·TOP/SIDE IR 2개·PC USB 수집 배치는 [README의 공통 설계 대조](README.md#남은-연동과-공통-설계-대조)를 따른다. 내부 분류 코드·`SERVO_TEST` 등을 합의된 장비 프로토콜로 사용하지 않는다.

## 검증 상태

최신 인수인계에는 Hybrid V4 Debug/Release x64·원본 Release 재빌드 성공, 도메인/통신 175개·영상 23개·운전 표시 142개·전체 네이티브 UI 845개 확인 항목 통과 및 원본 변경 파일 19개·실행 파일 SHA-256 확인이 기록되어 있다. 이번 README 편집에서 이를 재실행하지 않았다.

미리보기는 숨겨진 실제 MFC 창의 `WM_PRINT`/`WM_PRINTCLIENT` 출력이며 실제 카메라 영상·데스크톱 캡처·네트워크·물리 장비 검증이 아니다. 클라이언트 1920×1000, 1600×900, 1280×800에서 배치를 확인했다는 기록이다.

[WORK_REPORT.md](WORK_REPORT.md)와 [validation.txt](validation.txt)는 이전 제출 환경의 빌드 제한·과거 검증 기록이다. 최신 인수인계 결과와 해당 제출 과정의 MSB8041을 구분한 설명은 [README.md](README.md)에 정리했다. 실제 Arduino·Flask/API·카메라·AI·DB·장비 운전/배출 통합은 미검증이다.

다음 연동은 현재 UI 확인 → 통신·ID·오류 계약 합의 → Arduino 상태 → 명령/ACK/후속 상태 → 확정 결과/집계 → 실제 프레임 → 저장 응답/단절 복구 순서로 검토한다. 설정 영구 저장과 최신 UI의 실제 작업/레시피 운영도 남아 있다.
