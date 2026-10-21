# 서버 개발 상태·연결 시작점

업데이트: **2026-10-20 / 우지훈 / feature/opencv**

## 개발 진행상황 — 2026-10-20 / 우지훈

| 구분 | 확인 상태 |
| --- | --- |
| PC API → Pi MySQL | SSH 터널·인증·SELECT 1 성공, 사용자 실행 화면 확인 |
| 실제 DB 회차1 조회 | passages/1·MFC 특정/최신 조회 확인. 시뮬레이터 기록 MCP3008, LEFT 핀3·6 누락 |
| 실제 이미지 | 회차1 이미지 경로 NULL. 실제 촬영 결과 이미지 시험은 별도 |
| MFC | API health·DEMO 연결 확인. 실제 DB 결과·검출 사진의 최종 화면 검증은 별도 |
| Pi Flask → PC API | 담당자 문서 수신·LAN 시험 준비. 실제 웹 표시 성공은 아직 미확인 |
| API Pi 이전 | PC Flask 연결 시험 성공 후 진행. 배포·서비스 등록 미완료 |

- 최종 배치는 PC에 검사 프로그램·MFC, Pi에 ASP.NET Core API·Flask·MySQL이다. 검사 프로그램·MFC·Flask는 API를 사용하고 DB 접근은 ASP.NET Core만 담당한다.
- 검사 저장 목표는 PC 결과 취합 → JSON API 요청 → C# Controller/DTO·Service·Repository → DB 검사 회차/결과/불량 상세다. 이미지 업로드·중복 방지·동일 결과 재전송을 포함해 후속 구현이 필요하다.
- 불량 유형별 불량률 집계·기준 초과에 따른 공정 점검 알림은 아직 실제 연동되지 않았다. 로컬 MFC 알림 화면의 고정 시연 데이터와 구분한다.
- 시험 성공 뒤 API를 Linux ARM64 환경에 맞춰 Pi로 배포하고, Flask는 같은 Pi의 localhost API를 사용하며 MFC·PC 검사 프로그램은 Pi API 주소를 사용한다. 실행·종료·재시작은 Pi에서 관리할 예정이다.

**이번 원격 반영 범위는 README 5개의 진행상황뿐이다. 로컬의 새 실행 파일·비전 반환 헤더·개인 문서·시험 자료는 업로드하지 않는다.**

| 폴더 | 역할·상태 |
| --- | --- |
| api | 우지훈 ASP.NET Core API. 이번 브랜치 소스·실행·예제 추가 |
| flask_app | 김승환 사용자 웹 담당. 이번 업로드에서 기존 파일 변경 없음 |
| database | 김승환 MySQL 담당. 이번 업로드에서 기존 파일 변경 없음 |

사용자 방향은 Pi5에 ASP.NET Core API·Flask 웹·MySQL을 배치하고 DB 접근은 ASP.NET Core만 담당하는 구조다. PC는 MFC·C++ 검사다. 역할표·공통 계약 반영은 [팀장 검토](../docs/팀장검토_통합방향_20261019.md)를 요청하며 팀 전체 승인으로 간주하지 않는다.

2026-10-20 Flask 담당자 전달 기준으로 Flask와 MySQL은 Pi에서 실행 중이며 Flask는 ASP.NET Core API를 호출하는 연결 시험 단계다. API5000·Flask5001을 사용한다. 이번에는 PC API를 유지해 Pi Flask에서 접근하고, 시험 성공 후 API를 Pi로 이전한다. 담당자 전달 상태와 실제 웹 표시 검증 완료는 구분한다.

## 구현·검증·미완료

상태·단일/통합v2 검사 형식 검증·ID 발급, MySQL 연결 확인·기존 회차 조회, MFC 최신/특정 회차 3채널 결과·이미지 다운로드를 구현했다. 명시적 시험 모드의 6가지 화면 응답은 실제 검사 사진이 아닌 구분용 BMP다. MFC는 이미지3개를 함께 표시하며 영상 스트리밍이 아니다.

로컬 Release 빌드 경고0·오류0, HTTP96건(기존83+MFC13), 변환/이미지 경로19건·기본 시험 모드 비활성 확인. 폴더 재배치본은 아래 공유 검증에 별도 기록한다. 이 수치는 기존 자동 검증 기록이다. 10월20일 실제 DB 읽기 시험 결과는 아래 진행상황에 구분해 기록하며, 전체 MFC·Flask·장비 통합 완료를 뜻하지 않는다.

**남은 작업:** 실제 DB 결과의 MFC·Flask 화면 표시 검증, 검사 저장/중복방지/재전송·이미지 업로드, 결과 취합·자동 촬영·MCU 통합, 실제 불량률 집계·공정 점검 알림, API Pi 배포·서비스 운영.

## PC 실행

Visual Studio 2022 ASP.NET 워크로드·.NET SDK 9.0.316 또는 호환9.0 SDK(global.json)·.NET8 ASP.NET 런타임을 준비한다. 대상 net8.0이며 지원 종료2026-11-10 전에 버전 갱신을 검토한다.

- 솔루션: api/Manufacturing.Server.sln
- 로컬 실행: api/실행.cmd → http://127.0.0.1:5000/api/v1/health
- MFC 다른 PC 시험: api/실행_MFC연결시험.cmd → http://서버PC의LAN_IP:5000
- 기존 5000 서버가 있으면 해당 창에서 먼저 종료한다.

## DB 설정

api/src/Manufacturing.Server/appsettings.Local.example.json을 같은 폴더의 appsettings.Local.json으로 복사해 실제 정보를 입력한다. 실제 파일은 Git 제외다. 10월20일 실제 Pi DB component_inspection의 SELECT 전용 시험 계정으로 인증·조회 성공을 확인했다. 실제 비밀번호는 비공개 로컬 설정에만 보관한다. 저장 기능을 위해서는 별도 권한 협의가 필요하다.

Pi SSH22를 통한 실제 연결·터널 시험을 확인했다. PC API는 로컬13306 SSH 터널을 거쳐 Pi의127.0.0.1:3306 DB를 조회한다. SSH 계정과 MySQL 계정은 별개다. 최종 같은 Pi API→DB는127.0.0.1:3306을 사용한다. DB3306은 LAN에 새로 공개하지 않으며 SQL 생성/seed 적재를 자동 실행하지 않는다.

[통합 방향 검토](../docs/팀장검토_통합방향_20261019.md) · [API 요청 예제](api/examples/mfc.http)


## 공유 폴더 재배치 검증 — 2026-10-19

새 팀 구조로 재배치한 파일에서 C++ 검사 Release 빌드·실행 의존성 확인, 상단 전달25건(checks=25 errors=0), ASP.NET Core Release 빌드 경고0·오류0, HTTP96건을 다시 통과했다. USB 카메라·실제 DB·Pi·MFC 앱은 실행하지 않았다. SDK/패키지는 기존 로컬 설치·캐시를 사용했으며 신규 PC 다운로드부터의 검증은 아니다.
