# Flask 웹 — 김승환 / feature/flask

2026-10-21 기준. **Flask는 ASP.NET Core API를 호출하는 조회용 웹이다. DB 접근은 API가 담당한다.**

[오늘 작업 요약·완료/미완료](docs/WORK_SUMMARY_2026-10-21.md) ·
[API 계정 준비 결과](../database/docs/API_ACCOUNT_HANDOFF_2026-10-21.md) ·
[실제 Pi DB 점검 결과](../database/docs/DB_AUDIT_2026-10-21.md)

**PC 미리보기의 최신 UI·CSV와 Pi의 기존 실행본은 다르다.** 이번 Git 공유가 Pi를 자동 갱신하지 않는다.
최종 목표는 Pi 주소에서 실제 검출 이력·상세·CSV를 제공하는 것이며, 실제 전체 이력·CSV 연결과 최신 소스의 Pi 적용은 남아 있다.

## 2026-10-21 화면 검토

사용자 요청에 따라 흰색·회색과 얇은 테두리를 사용하는 실무용 모니터링 형태로 정리했다.
메뉴는 검사 조회/연동 준비로 나누고, 이름·준비 중 표시·검색/표/판정의 가독성을 개선했다.
목록 제목줄의 최신 회차순 왼쪽에 CSV 버튼을 추가했다. 가상 미리보기에서 날짜별 전체 예시를 내려받으며, 실제 CSV는 목록 API 연결 준비 상태다.
[기존과 달라진 점·PC 미리보기 실행](docs/UI_CHANGES_2026-10-21.md).
이 변경은 PC에서 검토했고 이번에 담당 브랜치로 공유하며 Pi에는 적용하지 않았다. API까지 포함한 최종 Pi 배포는 최종 점검 무렵 진행한다.
아래 Pi 배치·연동 표는 10/20에 확인한 이력이다.

## 지금 확인한 상태

| 항목 | 현재 상태 |
| --- | --- |
| Pi Flask | 192.168.0.204:5001, 배포·웹 표시 확인 |
| ASP.NET Core API | 우지훈 PC 192.168.0.101:5000에서 실행 |
| MySQL | Pi Docker MySQL 8.4.11, component_inspection, 업무 테이블 9개 |
| 실제 연동 시험 | Pi Flask → PC API → Pi DB의 가상 회차 1 조회 성공 |
| 최종 배치 | Flask·API·MySQL 모두 Pi. API·최신 Flask의 최종 배포는 최종 점검 무렵 |
| 재부팅 자동 실행 | 미설정. 10/20 백그라운드 실행과 달리 10/21 수동 실행은 해당 터미널을 유지해야 함 |

웹 주소: [Pi 검사 상세](http://192.168.0.204:5001/inspections/1).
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
| 통계·알림·설비·기준·검사 저장 | API 연결 준비 중. 완료된 기능으로 표시하지 않음 |

원문 OK/NG/UNDECIDABLE과 표시 PASS/DEFECT/HOLD를 구분한다.
미검사·실행 오류를 정상으로 채우거나 API 실패를 가상 데이터로 대체하지 않는다.
DATABASE는 조회 출처이며 실제 검출을 의미하지 않는다. 현재 DTO만으로 SIMULATOR 여부·물리 배출 완료를 확인할 수 없어 화면에도 한계를 안내한다.

미리보기는 기본 비활성이다. UI_PREVIEW_ENABLED=true인 개발 서버에서만
/preview/inspections, /preview/inspections/9002, /preview/data를 연다.
예시 12건은 app/preview_data.py에서 메모리로 생성하며 DB/API 호출·저장이 없다.
Pi에서 /preview/data가 404인 것을 확인했다.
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

현재 Pi 실행 폴더는 ~/flask_web_b2e1037, 배포 소스는 b2e1037이다.
이후 문서 커밋·푸시는 Pi의 실행 소스를 자동 갱신하지 않는다.
이 배포에 사용한 [API 주소 변경 도구](scripts/pi/link_flask_api_b2e1037.py)는
해당 릴리스·경로·실행 PID를 검증하는 전용 도구다.
새 clone이나 다른 실행 방식에 그대로 적용하지 않는다. 실행·복구 조건은 인계 안내를 읽는다.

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
