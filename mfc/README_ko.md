# ManufacturingHMI 현재 소스 안내

2026-10-20 제출본의 진입점은 `ManufacturingHMI.sln`이다. Visual Studio 2022·MSVC v143용 MFC·Windows SDK로 Debug/Release x64를 빌드한다. 프로젝트는 C++17·Unicode·UTF-8을 사용한다. 별도 외부 패키지나 실제 서버 인증정보는 포함하지 않는다.

## 현재 화면

기본 실행은 장비 연동 전 UI다. 초기 장비·서버·카메라 연결 및 확정 검사·수량·저장 상태를 성공으로 채우지 않는다. `CDataManager(true)`는 명시적인 모의 시험용 fixture이며 기본 앱은 이를 사용하지 않는다.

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

기존 `CAlarmDlg`, `CJobRecipeDlg`, `CCameraPreviewDlg`와 리소스는 보존했지만 현재 메인 메뉴에서 생성/연결하지 않는다. 기존 5개 메뉴와 별도 카메라 창이 현재 진입점에서 모두 열린다는 이전 설명은 적용하지 않는다.

서보 버튼 1~4는 보존된 로컬 시험 UI다. 최신 총3서보 우선안과 실제 물리 매핑은 [작업 보고](WORK_REPORT.md)의 통합 검토 항목이다. 코드의 `SERVO_TEST` 등 내부 명령을 합의된 장비 프로토콜로 사용하지 않는다.

## 검증 상태

이번 제출 과정의 정적 점검·빌드 제한과 이전 로컬 기록은 [WORK_REPORT.md](WORK_REPORT.md), [validation.txt](validation.txt)에 구분했다. 실제 Arduino·Flask/API·카메라·DB·장비 운전/배출·화면 실행을 이번에 검증하지 않았다.
