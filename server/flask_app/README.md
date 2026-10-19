# Flask 웹·API — 김승환 / feature/flask

기존 개인 구현에서 선별한 Flask 웹·API 초안입니다. 팀 저장소의 README·AGENTS·상태·계획·컨텍스트·결정·공통 인터페이스·Git 규칙을 읽고 담당 영역에 반영했습니다. 정식 장비 연동과 팀 공통 프로토콜 구현 완료를 뜻하지 않습니다.

**팀 공통 의미와 기존 코드 사이의 차이는 [호환성·검토 요청](TEAM_COMPATIBILITY.md)에 정리했습니다.** TOP 불량 상세·판정/불량 코드·카메라 측면 NOT_REQUIRED·6개 분류 경로를 현재 API가 모두 지원하는 것은 아닙니다. 관련 담당자 합의 없이 공통 계약을 변경하거나 자동 변환하지 않았습니다.

## 현재 범위

- 검사 현황·공정 모니터링·검사 이력·불량 분석·경고/조치·설비 이벤트·기준 화면.
- MySQL의 기존 업무 테이블 **9개** 사용. 관리용 테이블은 생성하지 않음.
- 검사·설비 값은 가상 데이터이며 실제 YOLO/OpenCV·MCU·MFC는 미연결.
- 우선 Pi에서 MySQL과 기존 Flask 웹을 연결해 확인하는 계획. ASP.NET Core 사용 여부는 팀원과 상의 후 결정.
- 로그인·API 인증은 아직 없음. 기본 접속 주소는 127.0.0.1.

## 폴더

```text
flask_app/
├─ app/                    Python API·모델·HTML·CSS·JavaScript
├─ scripts/                DB 확인·소량 시험 데이터 적재·API 예제
├─ tests/                  독립 DB를 사용하는 자동 테스트
├─ docs/                   현재 API·웹 사용 설명·Postman 예제
├─ .env.example            비밀번호가 비어 있는 설정 예시
├─ requirements.txt        실행 패키지
├─ requirements-dev.txt    테스트 패키지
├─ requirements-lock.txt   기존 PC에서 확인한 버전 목록
└─ run.py                  Waitress 실행 진입점
```

## 실행 전 준비

Pi의 OS·MySQL 설치 가능 버전·실제 IP는 작업 당일 확인합니다. 이 준비본을 Pi에서 직접 실행한 것은 아닙니다. Windows `.venv`는 복사하지 않습니다.

MySQL을 준비한 뒤 `../database/README.md`에 따라 빈 시험 DB에 `schema.sql`을 적용하고 로컬 DB 계정을 만듭니다. MySQL 8.2에서 검증한 SQL이며 MariaDB에 그대로 호환된다고 가정하지 않습니다.

`server/flask_app` 폴더에서 Linux/Pi 터미널:

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
cp .env.example .env
```

로컬 `.env`에 DB 계정과 직접 정한 비밀번호를 입력합니다. `.env`는 Git에 올리지 않습니다. `DB_HOST=127.0.0.1`이면 Flask가 실행되는 Pi 내부의 MySQL을 가리킵니다.

Windows PC의 기존 구현 확인용:

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
Copy-Item .env.example .env
```

설정 후 구조 확인·실행:

```bash
python scripts/prepare_dashboard.py
python run.py
```

Windows에서는 위 `python` 대신 `.\.venv\Scripts\python.exe`를 사용합니다. `setup.cmd`와 `scripts/setup_database.py`는 기존 Windows 로컬 관리자 초기 설정용이며, Pi의 관리자 인증 방식까지 자동 설정하는 도구는 아닙니다.

`prepare_dashboard.py`는 기존 레코드를 추가·교체·삭제하지 않습니다. 기존 DB의 테이블·컬럼·PK·NULL 정책을 확인하며, 모든 자료형과 제약의 의미를 완전히 비교하는 검사는 아닙니다. 빈 DB라면 모델의 업무 테이블 9개만 생성할 수 있습니다. 기존 구조 변경은 검토된 SQL로 따로 수행합니다.

## 소량 가상 데이터 — 선택

아직 업무 데이터가 없는 시험 DB에서만 실행합니다.

```bash
python scripts/load_test_data.py
```

`../database/seed_test_data.json`의 임의 데이터 20행을 한 트랜잭션으로 넣습니다. 제품 회차는 3개이며 정상·불량·판정불가가 각각 1개입니다. MCP는 TOP/LEFT/RIGHT, 카메라 모듈은 TOP만 예시로 넣어 검사 결과는 7행입니다. 카메라 모듈의 미실행 측면을 정상으로 채우지 않았습니다. 하나라도 기존 업무 기록이 있으면 중단합니다. 기존 PC의 924행을 덤프한 데이터가 아닙니다.

기간 필터는 **전체**로 선택하면 고정된 예제 날짜의 기록을 볼 수 있습니다. A/REJECT/HOLD 분류 경로와 핀 번호는 시험 예시이며 실물 배치 확정값이 아닙니다.

`scripts/demo.py`와 `demo.cmd`는 별도의 API 전송 예제로 실행할 때마다 새 기록을 추가합니다. 작은 JSON 데이터 적재와 중복 실행하지 않도록 용도를 구분합니다. 웹의 가상 시나리오·샘플 버튼도 실행하면 가상 기록을 추가할 수 있습니다.

## Pi 연결 확인

Pi의 SSH 터미널:

```bash
curl http://127.0.0.1:5000/api/ready
```

PC에서 같은 내부망의 Pi 웹을 확인할 때는 로컬 `.env`의 `SERVER_HOST`를 `0.0.0.0`으로 바꿔 서버를 재시작하고, PC 브라우저에 `http://실제_Pi_IP:5000/`를 입력합니다. 연결을 허용한 내부망에서 시험하며 인터넷 공개 운영 설정은 별도로 준비합니다. `0.0.0.0`은 서버가 듣는 주소이며 브라우저의 목적지 주소가 아닙니다.

## 테스트

```bash
python -m pip install -r requirements-dev.txt
python -m pytest -q
```

기본 테스트는 임시 SQLite를 사용합니다. MySQL 전용 테스트 2개는 별도의 격리 시험 설정이 없으면 제외됩니다. 실제 MySQL과 Pi 검증 여부는 아래 기록을 참고합니다.

## 팀과 맞출 내용

- TOP의 종류 분류와 라벨·렌즈 누락 검사 범위. 기존 코드는 TOP 불량 상세를 거부하며 새 제안 문서와 차이가 있음.
- 공통 검사 ID·회차 생성 시점·핀 번호·필수 검사·최종 판정 규칙.
- 가상/실제 구분·PC 영속 재전송·사진 저장 방식.
- 담당 경로·브랜치는 팀 안내대로 사용합니다. 현재 API 필드·코드는 확정된 팀 규약이 아니므로 대응·이행 방법을 합의해야 합니다.

## 팀 검토와 검증 범위

- 담당 브랜치는 `feature/flask`입니다. 팀원은 commit/push·보고까지 하고 팀장이 PR·main 병합을 담당합니다.
- 폴더 이동 후 SQLite 53 passed/2 skipped, 별도 MySQL 8.2에서 55 passed와 임시 HTTP 저장·조회·통계를 확인했습니다. 팀 반영 후 재실행 결과는 [담당 작업 보고](WORK_REPORT.md)에 기록합니다.
- 실제 Pi 실행·실물 정확도·MCU/MFC 통합·지속 부하·이미지 업로드·자동 알림 평가는 미검증입니다. 기존 API의 필수 검사/최종 판정 일관성 검증도 보강이 필요합니다.
- 저장 성공은 DB 기록 완료이며 실제 장치 동작/배출 완료를 뜻하지 않습니다. 이 앱은 MCU 공정 상태를 전이하거나 모터·서보를 구동하지 않습니다.

[공통 계약](../../docs/INTERFACES.md) · [팀 협업](../../docs/GITHUB_WORKFLOW.md) · [호환성 검토](TEAM_COMPATIBILITY.md)

이 반영 과정에서 기존 업무 DB를 수정하거나 ASP.NET Core 전환을 구현하지 않았습니다.
