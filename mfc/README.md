# ManufacturingHMI — API 검사 결과 조회

## INT-01 통신 수정본·양승희 인계 — 2026-10-21 10:54 KST

먼저 [양승희 MFC 작업요청](../docs/양승희_MFC_작업요청_20261021.md)과 [통합 변경/실제 시험 기록](../docs/INTEGRATION_CHANGELOG.md)을 읽는다. 이번 전달본은 기존 API 조회 구조에 실제 Mega COM·상태/검사 요청 수신·우선 STOP과 TOP/SIDE/정지 기록 표시를 연결한 버전이다. 지원 송신은 STATUS/HELP/STOP뿐이며 AUTO/MANUAL 구동·AI 호출/결과 송신·새 DB 저장은 후속이다.

Debug/Release·통신 모의94개·화면/조회 모의74 assertion·기존 MCU96그룹 통과 기록을 보존한다. 사용자 PC에서 비구동 USB 연결·STATUS·센서·STOP/HALT·해제/재연결을 확인했다. 재연결 상태 미수신 이력은 최종 재시험 정상과 함께 기록하며 원인은 미확정이다. 현재는 이 이슈로 다음 개발을 막지 않는 사용자 방침이다.

이 전달본의 main 병합은 아직 하지 않았다. 아래 ZIP 제출 당시의 Serial 미구현/실물 미시험·47개 원본 동일 문구는 2026-10-20 기준의 이전 기록이다. 현재 수정 범위와 결과는 위 문서를 우선한다. 이 빌드에는 별도 비전 시험 창을 추가하지 않았다.

- 담당: 양승희 / `feature/mfc` / `mfc/`
- 제출 기준: 사용자 제공 `ManufacturingHMI.zip`, 2026-10-20 KST.
- 구성: C++ MFC 운전 화면 / 점검·설정, ASP.NET Core API 검사 결과·이미지 GET 조회. 실제 장비 제어와 전체 통합 완료는 별도다.

## 실행과 빌드

Visual Studio 2022, C++ 데스크톱 개발, MSVC v143용 MFC/ATL, Windows SDK가 필요하다. 프로젝트는 C++17·Unicode·UTF-8이며 JSON 파싱에 Windows SDK의 C++/WinRT를 사용한다. WinHTTP·Windows Runtime 라이브러리는 소스의 링크 지시로 연결한다.

1. [ManufacturingHMI.sln](ManufacturingHMI.sln)을 연다.
2. **Debug / x64** 또는 **Release / x64**를 빌드한다.
3. `Ctrl+F5`로 실행한다. 기본 상태는 장비·서버 미연결이며 조회는 사용자가 시작한다.

VS 개발자 PowerShell에서 저장소 루트를 기준으로 빌드할 수도 있다.

~~~powershell
msbuild mfc/ManufacturingHMI.sln /t:Rebuild /p:Configuration=Debug /p:Platform=x64
msbuild mfc/ManufacturingHMI.sln /t:Rebuild /p:Configuration=Release /p:Platform=x64
~~~

## API 조회 사용법

점검·설정에서 **API 서버 기본 주소**, 조회 대상, 필요 시 양수 회차 ID를 입력하고 **연결 / 조회**를 누른다. 기본 개발 주소는 `http://127.0.0.1:5000`이다. API 서버는 별도로 실행해야 하며, 기본 주소에는 경로·사용자 계정·쿼리 문자열을 넣지 않는다. 다른 PC의 서버는 담당자에게 확인한 실제 주소와 포트를 사용한다.

| 조회 | 현재 클라이언트 경로 |
| --- | --- |
| 서버 상태 | `/api/v1/health` |
| 시험 불량·정상·보류·대기·실행 오류·카메라 모듈 | `/api/v1/mfc/demo/inspections/{defect,pass,hold,pending,error,module}` |
| DB 최근 검사 | `/api/v1/mfc/inspections/latest` |
| DB 특정 회차 | `/api/v1/mfc/inspections/{passage_id}` |

표의 중괄호는 선택 가능한 값/입력값을 나타낸다. 서버가 이 경로와 JSON 형식을 제공해야 한다. 이 클라이언트 구현을 팀 전체 최종 API 계약으로 확정한 것은 아니다.

작업 스레드가 health → 검사 JSON → 해당 이미지 순으로 조회하고, 한 조회 주기 완료 후 약 1초 대기한다. **조회 중지**로 중단한다. GET 전용이며 POST 저장·이미지 업로드는 구현하지 않았다. Flask 사용자 웹 주소는 `userWebBaseUrl`로 분리되어 있고 기본값은 미설정이다. 웹 검사 기록 버튼은 미설정 시 안내를 표시하며 API 주소를 웹 주소로 대신 사용하지 않는다.

## 화면과 데이터 처리

| 영역 | 현재 동작 |
| --- | --- |
| 운전 화면 | 같은 검사 묶음의 TOP/LEFT/RIGHT 정지 이미지, 검사 ID·품종·판정·불량·누락 핀·조회 상태 표시 |
| 점검·설정 | COM/Baud·MCU 미연결 상태, API 주소·조회 대상·회차·시작/중지, 물리 카메라 상태와 내장 수동 점검 |
| 시험/DB 구분 | 응답 `data_source`의 DEMO/DATABASE를 경로와 대조. DEMO는 실제 생산 집계로 취급하지 않음 |
| 검사/이미지 구분 | JSON 수신 시 이전 이미지 제거, 이미지 다운로드 결과를 같은 요청·검사 ID에만 반영 |
| 단절·오류 | 마지막 검사 결과를 과거 정보로 표시. PENDING·ERROR·NOT_REQUIRED·이미지 없음/404·디코딩 실패 구분 |
| 수량·저장·분류 | 현재 조회 API가 제공하지 않는 사실은 미확인으로 유지. 조회 횟수로 수량 증가나 MCU 분류 명령을 만들지 않음 |

이는 실시간 카메라 스트림이 아니다. API 이미지 수신이나 health 성공만으로 물리 카메라 연결·DB 준비·저장 성공·실제 배출을 표시하지 않는다. MCP 측면 핀은 LEFT 1~8, RIGHT 9~16이며 카메라 모듈 측면은 NOT_REQUIRED다. 파서는 필수 필드·채널 중복·상태·핀 범위와 최종 판정 모순을 검사한다.

HTTP는 같은 서버의 상대 경로만 사용하고 리디렉션·쿠키·자동 인증을 차단한다. JSON은 최대 1 MiB, 이미지는 최대 12 MiB이며 요청별 전체 대기는 최대 5초로 제한한다. 이 값은 현재 클라이언트 구현값이다.

## 소스 위치

| 파일/폴더 | 역할 |
| --- | --- |
| `ManufacturingHMI/ManufacturingHMIDlg.*` | 두 페이지·공통 UI, 조회 worker 소유·이벤트 반영·취소/세대 구분 |
| `ManufacturingHMI/Communication/CApiClient.*` | 비동기 WinHTTP 콜백 기반 GET·바이너리 이미지 요청 |
| `ManufacturingHMI/Communication/CInspectionReader.*` | 조회 작업 스레드·주기·취소·검사/이미지 이벤트 |
| `ManufacturingHMI/Communication/CInspectionParser.*` | Windows.Data.Json 파싱·검증·표시 문자열 |
| `ManufacturingHMI/Models/ApiInspection.h` | API 검사·카메라 결과·불변 이미지 버퍼·조회 이벤트 |
| `ManufacturingHMI/Dialogs/CMonitoringDlg.*`, `HmiTheme.*` | API 결과·검사 이미지 표시 및 공통 그리기 |
| `ManufacturingHMI/Dialogs/CConfigDlg.*`, `CManualDlg.*` | 조회 설정·내장 수동 점검 |
| `ManufacturingHMI/Core/`, `Models/`, `Communication/CSerialManager.*` | 기존 상태·명령·모델·미구현 실제 Serial 경계 |

기존 알람·작업/레시피·카메라 팝업 클래스와 리소스는 보존했으나 현재 두 메뉴에서 독립 화면으로 생성하지 않는다. 메인 리소스와 하위 Dialog의 동적 컨트롤, `$(ProjectDir)` 포함 경로를 유지한다.

## 검증과 남은 작업

이번 ZIP 제출본은 **VS 2022 / MSVC 14.44(v143) / MFC 환경에서 Debug·Release x64 전체 재빌드 성공**을 확인했다. 소스·프로젝트·리소스·솔루션 47개는 ZIP과 동일하게 반영한다. 빌드 실행 환경의 중복 Path/PATH는 자식 프로세스 환경에서 정규화했으며 프로젝트 설정·원본 소스는 수정하지 않았다.

실제 API 서버·DB·이미지 응답·UI 실행·실시간 카메라·Arduino·모터/서보·물리 배출은 이번 제출 과정에서 시험하지 않았다. ZIP의 이전 README/validation은 현재 API 구현과 설명이 달라 최신 검증 근거로 사용하지 않았다. 상세 범위는 [작업 보고](WORK_REPORT.md)를 참고한다.

서보 1~4 UI와 팀의 총3서보 우선안, 측면 시간 추정과 TOP/SIDE 센서 기준, COM 소유자·MCU 규약, API/DB·오류/복구 의미는 담당자 간 검토가 필요하다. [공통 계약](../docs/INTERFACES.md)을 임의 변경하지 않으며 MCU가 공정 전이·최종 출력 허용을 결정한다. 팀원은 담당 브랜치에 commit/push·보고하고 PR 생성·main 병합은 팀장이 담당한다.
