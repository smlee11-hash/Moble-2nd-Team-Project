# Arduino 메인·보조 컨베이어 통합 시험 — INT-02

**`arduino_test`는 Arduino 통합 시험 전용 브랜치다.** 통합 스케치, 직접 참조하는 메인·보조 원본, 장비 없는 시험, 시험 인계 문서만 들어 있다.

## 처음 내려받아 사용할 때

**[로컬 내려받기·Pull·Arduino 사용 방법](docs/GETTING_STARTED.md)**부터 확인해야 됨.

처음 받는 경우 별도 폴더에 `arduino_test` 브랜치를 clone한다. 이미 해당 브랜치를 받은 전용 폴더가 있으면 변경 사항 확인 후 `git pull --ff-only origin arduino_test`로 갱신한다. 구체적인 명령과 수정 중 충돌 대응은 위 문서에 있다.

## 현재 상태와 다음 작업

- 실제 Mega 업로드·부팅, STATUS/LINK_STATUS, STOP/HALT 응답, TOP 감지 후 670ms 출력 정지 로그까지 확인함.
- **S1이 배출 도중 멈추는 문제가 남아 있음.** 실제 SIDE 조기 감지 FAULT, 막대의 TOP 재감지 가능성, 모의 재현을 구분해야 됨.
- 통합본의 정상 카메라/MCP 수거, 메인→보조 불량 분류, 실제 구동 중 STOP은 아직 완료로 판정하지 않음.
- 먼저 **[전체 인계](ARDUINO_TEST_HANDOFF.md)** → **[실제 결과·미해결 문제](docs/ARDUINO_TEST_RESULTS_20261021.md)** → **[현장 시험 순서·명령](docs/INT02_HARDWARE_TEST_GUIDE.md)**을 읽어야 됨.

## 파일 구성

| 경로 | 포함 이유 |
| --- | --- |
| `arduino/integration/main_aux_sorting/` | 실제 업로드할 통합 스케치·설정·컴파일 helper |
| `arduino/bench/main_sorting_test/main_sorting_test.ino` | 통합 코드가 직접 참조하는 메인 원본 |
| `sorting/bench/aux_sensorless_main_bridge_D11/` | 직접 참조하는 보조 원본 `.ino`와 헤더 |
| `tests/bench/main_sorting/` | 메인 회귀 96그룹과 공용 장비 스텁 |
| `tests/integration/main_aux_sorting/` | 통합 47그룹·센서/서보 문제 재현 3그룹 |
| `docs/` | 내려받기·실제 시험·통합 변경·인계 기록 |

`sorting`과 `arduino/bench`의 파일도 통합 빌드에 필요하므로 폴더 구조를 유지해야 됨. 통합 `.ino`만 복사하면 빌드되지 않음.

원본 제어 로직·핀·각도·타이밍은 유지했다. MFC·YOLO·OpenCV·서버 소스는 이 브랜치의 현재 파일 구성에 포함하지 않는다. 전체 프로젝트는 `main`과 각 담당 브랜치에서 관리한다.

기존 커밋 이력을 보존한 후속 정리 커밋이므로 과거 커밋에는 이전 전체 프로젝트 파일이 남아 있다. **이 시험 브랜치 전체를 main에 병합하면 파일 삭제까지 반영되므로 그대로 병합하면 안 됨.** 시험 후 필요한 코드·시험 기록만 팀장이 검토해서 별도 반영해야 됨.
