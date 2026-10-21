# Flask 웹 — 김승환 / feature/flask

2026-10-21 기준. **Flask는 ASP.NET Core API를 호출하는 조회용 웹이다. DB 접근은 API가 담당한다.**

**후속 탭 기능 구현:** 최근 품질 현황·점검 알림 GET, 작업 기록 조회, 한 회차의 불량 분석·기준 버전과 연결 진단을 구현했다. 알림 확인·조치 입력·해제는 MFC 전용이며 웹 입력/쓰기 버튼은 없다. 다른 탭에 가상 데이터를 채우지 않는다. [탭별 기능·규칙 반영·남은 일](docs/WORKSPACE_FUNCTIONS_2026-10-21.md).
이 후속 소스는 아직 Pi에 적용하지 않았다. 아래 eac8b09는 이전 UI의 실제 Pi 적용 기록이다.

[오늘 작업 요약·완료/미완료](docs/WORK_SUMMARY_2026-10-21.md) ·
[API 계정 준비 결과](../database/docs/API_ACCOUNT_HANDOFF_2026-10-21.md) ·
[실제 Pi DB 점검 결과](../database/docs/DB_AUDIT_2026-10-21.md)

**최신 UI를 Pi 5001에도 적용했다.** 실행 소스는 eac8b09, 폴더는 `~/flask_web_eac8b09`이며 가상 데이터·미리보기 CSV 모듈은 배포하지 않았다.
[실제 Pi 적용·PC 확인 결과](docs/PI_UI_DEPLOYMENT_2026-10-21.md).
실제 전체 이력·CSV 연결은 남아 있다. API 담당자가 날짜별 목록 조회를 준비하면 Flask 목록/CSV에 연결해 실제 데이터로 검증한다.

## 2026-10-21 화면 검토

사용자 요청에 따라 흰색·회색과 얇은 테두리를 사용하는 실무용 모니터링 형태로 정리했다.
메뉴는 검사 조회/연동 준비로 나누고, 이름·준비 중 표시·검색/표/판정의 가독성을 개선했다.
목록 제목줄의 최신 회차순 왼쪽에 CSV 버튼을 추가했다. 가상 미리보기에서 날짜별 전체 예시를 내려받으며, 실제 CSV는 목록 API 연결 준비 상태다.
[기존과 달라진 점·PC 미리보기 실행](docs/UI_CHANGES_2026-10-21.md).
PC 검토 후 사용자 요청으로 최신 UI를 Pi에 적용했다. 가상 예시는 PC 개발 환경에만 남기고 Pi는 실제 조회 웹으로 구성했다.
API까지 포함한 최종 Pi 통합 배포는 최종 점검 무렵 진행한다.

## 지금 확인한 상태

| 항목 | 현재 상태 |
| --- | --- |
| Pi Flask | 192.168.0.204:5001, eac8b09 최신 UI 적용·PC HTTP 확인 |
| ASP.NET Core API | PC 실행 구성 유지. 기존 API 설정을 보존했으며 이번 UI 배포에서 API readiness는 다시 시험하지 않음 |
| MySQL | Pi Docker MySQL 8.4.11, component_inspection, 업무 테이블 9개 |
| 실제 연동 시험 | 10/20 Pi Flask → PC API → Pi DB의 가상 회차1 조회 성공. 최신 UI 적용 확인과 별도 이력 |
| 최종 배치 | Flask·MySQL은 Pi. API Pi 이전·이미지·최종 통합은 최종 점검 무렵 |
| 프로세스 유지 | 새 배포는 SSH 종료 후 유지. 재부팅 자동 실행은 미설정 |

웹 주소: [Pi 검사 이력 화면](http://192.168.0.204:5001/inspections) · [회차1 상세](http://192.168.0.204:5001/inspections/1).
같은 내부망에서 접근하며 Pi와 API PC, 기존 API의 DB 접속 경로가 유지되어야 한다.
주소는 이번 시험 환경 값이며 다른 내부망에서는 다시 확인한다.

[오늘 작업 요약](docs/WORK_SUMMARY_2026-10-20.md) ·
[실제 조회 시험 결과](docs/PI_PC_API_READ_TEST_2026-10-20.md) ·
[우지훈 담당자 인계·Pi 실행 안내](docs/PI_RUNBOOK_2026-10-20.md)

## 구현한 화면과 준비 중인 기능

| 구분 | 구현 내용·제한 |
| --- | --- |
| 검사 현황 / | API 실행·DB 읽기 상태, 최신 또는 번호별 회차 조회 |
| 검사 상세 /inspections/1 | 품종·작업/검사 ID·원문/표시 판정·TOP/LEFT/RIGHT·누락 핀·원본 검사 결과 |
| 검사 이력 /inspections | 목록 준비 안내와 번호별 상세 진입. 실제 전체 목록 API는 아직 없음 |
| 이미지 | API의 고정 이미지 경로를 통해 조회. 현재 시험 자료의 이미지는 미준비 |
| 가상 이력·상세 | 명시적으로 미리보기를 켠 개발 환경에서만 예시 12건 검색·페이지·상세 확인 |
| 가상 CSV | `/preview/inspections.csv?date=YYYY-MM-DD`. 해당 한국 날짜의 전체 예시를 내려줌. 실제 데이터 CSV가 아님 |
| 공정 모니터링 | 최근 공정 품질 감시와 현재/번호별 작업 기록 조회. 실제 센서·구동부·배출 확인은 보류 |
| 불량 분석 | 최근 품질 감시와 한 회차의 카메라 판정·원본 상세를 분리. 기간 전체 통계는 대기 |
| 검사 기준 | 해당 회차의 검사 항목·기록된 버전 조회. 현재 설정과 구분하고 규칙 편집은 제공하지 않음 |
| 설비 이벤트 | API·DB 연결 진단과 이벤트 전용 화면. 실제 이벤트 조회는 대기 |
| 점검 알림 | 상태/한도별 목록·상세·확인/해제 시각 조회. 작성자·전체 조치 이력은 API 준비 전 |

원문 OK/NG/UNDECIDABLE과 표시 PASS/DEFECT/HOLD를 구분한다.
미검사·실행 오류를 정상으로 채우거나 API 실패를 가상 데이터로 대체하지 않는다.
DATABASE는 조회 출처이며 실제 검출을 의미하지 않는다. 현재 DTO만으로 SIMULATOR 여부·물리 배출 완료를 확인할 수 없어 화면에도 한계를 안내한다.

미리보기는 기본 비활성이다. UI_PREVIEW_ENABLED=true인 개발 서버에서만
/preview/inspections, /preview/inspections/9002, /preview/data를 연다.
예시 12건은 PC 개발 저장소의 app/preview_data.py에서 메모리로 생성하며 DB/API 호출·저장이 없다.
현재 Pi 배포에는 이 파일과 가상 CSV 모듈을 포함하지 않았다. Pi의 모든 미리보기 경로가 404인 것을 확인했다.
[변경 전후](docs/HISTORY_UI_CHANGES_2026-10-20.md) · [DB 점검표](../database/TABLE_CHECKLIST_2026-10-20.md)

## 새 개발 환경에서 실행

이 담당 폴더에서 실행한다. 기존 Pi 배포 폴더에 가상환경·설정을 덮어쓰는 절차가 아니다.

~~~bash
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-lock.txt
~~~

.env가 없는 새 환경에만 .env.example을 .env로 복사한다.
Windows에서는 py -3 -m venv .venv와 .venv/Scripts/python.exe를 사용한다.
설정 예시는 다음과 같다.

~~~dotenv
API_BASE_URL=http://192.168.0.101:5000
API_TIMEOUT_SECONDS=5
SERVER_HOST=0.0.0.0
SERVER_PORT=5001
UI_PREVIEW_ENABLED=false
~~~

~~~bash
.venv/bin/python run.py
~~~

run.py는 Waitress로 웹을 실행한다. 위 명령은 터미널에서 실행되므로 종료하면 웹도 종료된다.
Pi의 기존 백그라운드 배포 실행과 신규 수동 실행을 혼동하지 않는다.

- 지금은 API가 다른 PC에 있어 API_BASE_URL에 그 PC 주소를 쓴다.
- API도 같은 Pi OS로 옮긴 뒤에는 http://127.0.0.1:5000으로 바꾸고 재시험한다.
- .env.example의 localhost API 주소는 같은 Pi 배치용 기본 예시다.
- PC 브라우저는 Pi IP:5001을 연다. 0.0.0.0은 수신 설정이다.
- Flask와 API가 서로 다른 컨테이너이면 localhost 의미가 달라지므로 네트워크 주소를 별도 확인한다.
- Flask에는 DB 비밀번호·DB_HOST·DB_USER 설정이 필요 없다. 실제 .env와 백업은 Git에 올리지 않는다.

현재 Pi 실행 폴더는 `~/flask_web_eac8b09`, 실행 소스는 eac8b09다.
[고정 배포 도구·재현 방법](scripts/pi/deploy_ui_eac8b09/README.md)은 기존 Flask 설정과 가상환경을 보존하고 실제 조회 웹만 배포한다.
기존 `~/flask_web_b2e1037`은 복구용과 공유 가상환경이므로 삭제하지 않는다.
이후 문서 커밋·푸시는 Pi의 실행 소스를 자동 갱신하지 않는다. 이전 b2e1037 전용 API 주소 변경 도구는 새 실행본에 사용하지 않는다.

## 시험

~~~bash
.venv/bin/python -m pip install -r requirements-dev.txt
.venv/bin/python -m pytest -q
~~~

기본 tests_api는 로컬 HTTP 시험 서버로 웹/API 계약과 오류·미리보기 분리를 확인한다.
SQLite나 MySQL에 접속하지 않는다. 10/21 웹·CSV 시험 65개와 실제 Pi 조회 시험의 근거·범위는
[작업 보고](WORK_REPORT.md)와 [실제 시험 결과](docs/PI_PC_API_READ_TEST_2026-10-20.md)에 구분했다.
실제 검사 저장·전체 목록·이미지·MFC/장비 통합이 검증됐다는 뜻은 아니다.

## 보존한 이전 DB 관리자 도구

기존 모델·직접 DB 라우트·tests/·scripts/load_test_data.py 등은 이전 관리자 도구/회귀 자료다.
기본 웹 팩토리·run.py·wsgi.py에서는 가져오거나 등록하지 않는다.
requirements-database-tools.txt는 별도 관리자 작업에만 사용한다.
웹 배포·연동을 위해 초기화/가상 데이터 로더를 실행하지 않는다. demo.cmd는 비활성화했다.

[웹 사용법](docs/USER_GUIDE.md) · [웹/API 계약](docs/API.md) ·
[API 후속 항목](API_INTEGRATION.md) · [이전 초안과 팀 계약의 차이](TEAM_COMPATIBILITY.md)
