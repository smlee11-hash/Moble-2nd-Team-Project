# 서버 개발 상태·연결 시작점

업데이트: **2026-10-19 / 우지훈 / feature/opencv**

| 폴더 | 역할·상태 |
| --- | --- |
| api | 우지훈 ASP.NET Core API. 이번 브랜치 소스·실행·예제 추가 |
| flask_app | 김승환 사용자 웹 담당. 이번 업로드에서 기존 파일 변경 없음 |
| database | 김승환 MySQL 담당. 이번 업로드에서 기존 파일 변경 없음 |

사용자 방향은 Pi5에 ASP.NET Core API·Flask 웹·MySQL을 배치하고 DB 접근은 ASP.NET Core만 담당하는 구조다. PC는 MFC·C++ 검사다. 역할표·공통 계약 반영은 [팀장 검토](../docs/팀장검토_통합방향_20261019.md)를 요청하며 팀 전체 승인으로 간주하지 않는다.

최신 feature/flask는 아직 SQLAlchemy DB 직접 접근 웹·API다. API 경유 이행이 필요하며 두 서버 기본 포트 5000 충돌도 해소해야 한다. ASP.NET Core 5000 유지·Flask 별도 포트는 팀 확인 후 적용한다. 이 업로드는 Flask 전환/삭제/병합 작업이 아니다.

## 구현·검증·미완료

상태·단일/통합v2 검사 형식 검증·ID 발급, MySQL 연결 확인·기존 회차 조회, MFC 최신/특정 회차 3채널 결과·이미지 다운로드를 구현했다. 명시적 시험 모드의 6가지 화면 응답은 실제 검사 사진이 아닌 구분용 BMP다. MFC는 이미지3개를 함께 표시하며 영상 스트리밍이 아니다.

로컬 Release 빌드 경고0·오류0, HTTP96건(기존83+MFC13), 변환/이미지 경로19건·기본 시험 모드 비활성 확인. 폴더 재배치본은 아래 공유 검증에 별도 기록한다. 실제 Pi·MySQL·MFC 통합 완료가 아니다.

**남은 작업:** 실제 DB 인증/조회·MFC 앱 연결, 저장/중복방지/재전송·이미지 업로드, 자동 촬영·MCU 통합, Pi 배포·자동 실행, Flask API 클라이언트 이행.

## PC 실행

Visual Studio 2022 ASP.NET 워크로드·.NET SDK 9.0.316 또는 호환9.0 SDK(global.json)·.NET8 ASP.NET 런타임을 준비한다. 대상 net8.0이며 지원 종료2026-11-10 전에 버전 갱신을 검토한다.

- 솔루션: api/Manufacturing.Server.sln
- 로컬 실행: api/실행.cmd → http://127.0.0.1:5000/api/v1/health
- MFC 다른 PC 시험: api/실행_MFC연결시험.cmd → http://서버PC의LAN_IP:5000
- 기존 5000 서버가 있으면 해당 창에서 먼저 종료한다.

## DB 설정

api/src/Manufacturing.Server/appsettings.Local.example.json을 같은 폴더의 appsettings.Local.json으로 복사해 실제 정보를 입력한다. 실제 파일은 Git 제외다. 최신 feature/flask의 3306/component_inspection/inspection_app은 예시이며 Pi 실제 계정 생성·비밀번호·권한은 미확인이다. 초기 조회는 SELECT 권한부터 확인한다.

Pi SSH는 moble@192.168.0.204, 우선22·활성화 사용자 확인이며 실제 연결 미검증이다. SSH 계정과 MySQL 계정은 별개다. 최종 같은 Pi API→DB는 127.0.0.1을 사용하며 PC API→Pi DB는 개발 시험용이다. SQL 생성/seed 적재를 자동 실행하지 않는다.

[통합 방향 검토](../docs/팀장검토_통합방향_20261019.md) · [API 요청 예제](api/examples/mfc.http)


## 공유 폴더 재배치 검증 — 2026-10-19

새 팀 구조로 재배치한 파일에서 C++ 검사 Release 빌드·실행 의존성 확인, 상단 전달25건(checks=25 errors=0), ASP.NET Core Release 빌드 경고0·오류0, HTTP96건을 다시 통과했다. USB 카메라·실제 DB·Pi·MFC 앱은 실행하지 않았다. SDK/패키지는 기존 로컬 설치·캐시를 사용했으며 신규 PC 다운로드부터의 검증은 아니다.
