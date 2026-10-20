# Flask 웹 — ASP.NET Core API 연결

2026-10-20 / 김승환 / feature/flask

브라우저 → **Flask :5001 → ASP.NET Core API :5000 → MySQL** 구조다. Flask는 HTTP GET만 보내며 MySQL 연결·자격 증명·테이블 초기화·검사 저장을 수행하지 않는다. 기존 DB 9개 테이블과 데이터는 그대로 사용한다.

## 현재 연결한 기능

### 검사 이력·상세 UI 준비 — 2026-10-20 후속

- `/inspections`: 전체 목록의 자리와 검색 조건을 분리했다. 실제 목록 API가 없어 목록은 준비 중이며, 번호로 `/inspections/<id>` 상세 조회는 가능하다.
- `/inspections/<id>`: 같은 회차의 품종·작업/검사 ID·원문/종합 판정·3채널·불량 상세·출처/배출 확인 제공 여부를 표시한다.
- **개발용 가상 화면**: `UI_PREVIEW_ENABLED=true`로 명시 실행한 경우에만 `/preview/inspections`와 `/preview/inspections/9002`를 연다. 날짜·품종·상태·회차 검색, 5/10건 페이지 이동과 검색 조건 유지를 예시12건으로 확인한다. DB/API를 호출하거나 저장하지 않는다.
- 기본값은 `UI_PREVIEW_ENABLED=false`다. 공유 Pi의 기본 웹은 미리보기를 비활성화한다. 실제 API 장애를 가상 데이터로 대체하지 않는다. 현재 PC의 화면 검토 서버만5002를 사용하며 코드 기본값/최종 예정 Flask 포트는5001을 유지한다.
- 예전 `exports/Flask_API_전환_2026-10-20.zip`은 이전 전환 버전이다. 이번 UI 변경은 최신 담당 브랜치 소스에 포함된다.

화면의 검색 기준은 UI 검토안이며 아직 없는 서버 목록 API 계약을 확정하지 않는다. 상세한 [변경 전후](docs/HISTORY_UI_CHANGES_2026-10-20.md)와 [9테이블 점검표](../database/TABLE_CHECKLIST_2026-10-20.md)를 참고한다.

- API 실행 상태와 API를 통한 DB 읽기 연결을 구분해 표시한다.
- 최신 회차 1건 또는 실제 정수 회차 ID로 조회한다.
- TOP/LEFT/RIGHT, 누락 핀, DB 원문 결과와 API 종합 판정을 표시한다. 재검사/복수 항목도 원문에서 모두 보존한다.
- API가 제공하는 검사 이미지 경로만 Flask의 고정 프록시를 통해 조회한다. 파일이 없으면 미준비로 표시한다.
- 404 빈 DB/없는 회차, 503 연결 실패, 504 시간 초과, 잘못된 응답을 구분한다. 가상 데이터·DB 직접 접근으로 대체하지 않는다.

**현재 API에는 전체 회차 목록·통계·알림·설비·기준·저장 기능이 없다.** 해당 기존 메뉴는 연동 준비 중으로 표시한다. 최신 1건을 전체 수량/불량률로 계산하지 않는다. API의 data_source=DATABASE는 DB에서 읽었다는 뜻으로, 실제 검출 데이터임을 보장하지 않는다. 현재 DTO는 SIMULATOR 여부나 물리 배출 확인을 전달하지 않으므로 그 범위도 화면에 명시한다.

## 설정과 실행

Python 실행 환경을 만들고 이 폴더에서 실행한다. Pi 실기 배포는 아직 완료하지 않았으며 아래는 배포 절차다.

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
cp .env.example .env
python run.py
```

Pi에 venv 모듈이 없으면 OS의 python3-venv 패키지를 준비한다. Windows에서는 `py -3 -m venv .venv`, `.\.venv\Scripts\python.exe`를 사용한다. `setup.cmd`는 없는 설정 예시를 복사하며, `start.cmd`는 웹만 실행한다.

```dotenv
API_BASE_URL=http://127.0.0.1:5000
API_TIMEOUT_SECONDS=5
SERVER_HOST=127.0.0.1
SERVER_PORT=5001
UI_PREVIEW_ENABLED=false
```

- Flask와 API가 같은 Pi OS에서 실행되면 위 API 주소를 사용한다. API가 먼저 실행 중이어야 실제 결과를 조회할 수 있다. API가 내려가도 웹과 연결 오류 안내는 표시된다.
- PC에서 Pi 웹을 보려면 Pi의 `.env`에서 `SERVER_HOST=0.0.0.0`으로 설정하고 허용된 내부망에서 `http://192.168.0.204:5001/?passage_id=1`을 연다. 0.0.0.0은 브라우저 목적지 주소가 아니다.
- PC에서 Flask를 개발하고 API만 Pi에 있으면 API_BASE_URL은 해당 API의 접근 가능한 HTTP 주소로 설정한다. 이 경우 API 수신/네트워크는 담당자가 확인한다.
- Flask를 별도 컨테이너에 배포하면 컨테이너의 localhost는 Pi OS/API를 가리키지 않는다. Docker 네트워크 주소를 별도 설정한다.
- API_URL에 DB 비밀번호를 넣지 않는다. Flask `.env`에 DB_HOST/DB_USER/DB_PASSWORD 설정이 필요 없다. 실제 설정은 Git에 올리지 않는다.
- API는5000·Flask는5001로 분리한다. localhost의 같은 포트를 지정하면 시작 시 오류로 알린다.

Pi의 기존 가상 MCP3008 회차 **ID1**은 TOP OK·LEFT NG(핀3·6)·RIGHT OK·최종NG, 이미지 미준비 상태다. API 배포와 DB 연결이 확인된 뒤 웹의 회차 번호1로 연결 시험한다. 이 기록을 실제 생산 집계로 취급하지 않는다.

## 테스트·검증

```bash
python -m pip install -r requirements-dev.txt
python -m pytest -q
```

기본 테스트는 `tests_api/`의 실제 로컬 HTTP 서버와 ASP.NET Core 응답 형식을 사용하며 SQLite/MySQL이 필요 없다. DB 라이브러리 import를 차단한 새 Python 프로세스에서도 웹 시작·페이지·health가 동작하는 것을 확인한다. 실제 담당 API 코드 사본을 빌드해 임시 MySQL의 SELECT 전용 계정→ASP.NET Core→Flask까지 따로 검증했다. 자세한 실제 결과와 한계는 [작업 보고](WORK_REPORT.md)를 확인한다.

## 이전 DB 도구와 자료

`app/database_tools.py`, `database_config.py`, 기존 모델/직접DB 라우트·템플릿·`tests/`는 이전9테이블 관리자 도구/회귀 자료다. 기본 웹 팩토리·run.py·wsgi.py는 이들을 가져오거나 등록하지 않는다. 이전 HTTP 라우트는 명시적인 TESTING 팩토리에서만 등록한다. 별도 관리자 목적에서만 `requirements-database-tools.txt`를 설치하고 초기화/적재 도구를 실행한다. 웹 배포 준비 과정에서 이 DB 도구를 실행할 필요가 없다. 기본 `requirements.txt`와 잠금 목록에는 DB 드라이버/ORM이 없다.

기존 scripts/demo.py는 과거 DB 직접 API의 전송 예제이므로 새 웹에 사용하지 않는다. demo.cmd와 웹의 가상 적재/조치/상태 변경 기능은 비활성화했다. 초기 DB 데이터 적재는 DB 담당자의 명시적인 관리자 작업이며 웹에서 우회 실행하지 않는다.

[웹 사용법](docs/USER_GUIDE.md) · [웹/API 계약](docs/API.md) · [API 담당자 후속 항목](API_INTEGRATION.md) · [이전 초안과 팀 계약의 차이](TEAM_COMPATIBILITY.md)
