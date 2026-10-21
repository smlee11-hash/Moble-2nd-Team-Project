# arduino_test 로컬 내려받기·Pull·사용 방법

이 문서는 Windows PowerShell 기준이다. Git과 Arduino IDE가 설치된 PC에서 사용한다. 저장소가 Private이므로 초대를 수락한 GitHub 계정으로 인증해야 됨. 토큰·비밀번호를 명령이나 코드에 적으면 안 됨.

## 1. 처음 받는 사람 — 별도 폴더에 Clone

기존 프로젝트나 본인 작업 브랜치가 있는 폴더에 덮어쓰지 말고 새 전용 폴더를 사용해야 됨. 아래 경로는 예시이며 공백 없는 경로로 바꿔도 됨. `C:\work\arduino_test`가 이미 존재한다면 다른 빈 경로를 골라야 됨.

```powershell
New-Item -ItemType Directory -Force C:\work | Out-Null
git clone --branch arduino_test --single-branch https://github.com/smlee11-hash/Moble-2nd-Team-Project.git C:\work\arduino_test
Set-Location C:\work\arduino_test
git branch --show-current
git log -1 --oneline
```

브랜치 출력이 `arduino_test`이면 맞게 받은 것임. 인증 창이 뜨면 초대받은 계정으로 로그인해야 됨. `Repository not found`나 권한 오류가 나면 초대 수락 여부와 로그인 계정부터 확인해야 됨.

`--single-branch`로 시험 브랜치를 받는다. 현재 파일은 통합 시험 전용이며 기존 커밋 이력은 보존되어 있음.

## 2. 이미 받은 시험 전용 폴더 — 최신 내용 Pull

장비를 정지한 뒤, 위에서 받은 **시험 전용 폴더**에서 실행해야 됨.

```powershell
Set-Location C:\work\arduino_test
git branch --show-current
git status --short --branch
```

현재 브랜치가 `arduino_test`이고 수정·미추적 파일이 없을 때:

```powershell
git pull --ff-only origin arduino_test
git log -1 --oneline
```

- `Already up to date.`는 최신 상태임.
- 수정한 파일이 있으면 먼저 본인 변경 내용을 확인하고 보존해야 됨. 수정 중인 상태에서 강제로 덮어쓰거나 `reset --hard`하면 안 됨. 필요한 시험 수정은 확인 후 해당 파일만 commit하고 변경 파일·시험 결과를 보고해야 됨.
- `Not possible to fast-forward`가 나오면 본인 커밋과 원격 커밋이 갈라진 상태임. force push나 임의 rebase를 하지 말고 현재 `git status`·`git log -5 --oneline`과 오류를 팀장에게 전달해야 됨. 기존 폴더를 그대로 두고 다른 새 폴더에 1번 방법으로 clone하면 최신 기준을 별도로 확인할 수 있음.
- 현재 브랜치가 `main` 또는 본인 `feature/...`라면 이 Pull 명령을 실행하면 안 됨. 기존 폴더는 그대로 두고 1번 방법으로 별도 clone해야 됨.

## 3. 가장 먼저 읽을 문서와 스케치 위치

1. 루트 `ARDUINO_TEST_HANDOFF.md`: 현재 코드 구조·설정·서보 중도 정지 문제·남은 시험.
2. `docs/ARDUINO_TEST_RESULTS_20261021.md`: 실제 성공/문제/미실행과 원문 로그.
3. `docs/INT02_HARDWARE_TEST_GUIDE.md`: 시험 순서와 실제 시리얼 명령.
4. `arduino/integration/main_aux_sorting/main_aux_sorting.ino`: 실제 통합 시험 대상.

Arduino IDE에서 **파일 → 열기**로 위 `.ino`를 열면 됨. IDE는 코드 확인과 시리얼 모니터에 사용할 수 있음. 시리얼은 **115200bps / Newline**, 보드는 **Arduino Mega or Mega 2560**, 포트는 해당 PC의 실제 Mega 포트를 선택해야 됨. COM4는 기존 시험 PC에서 확인한 값이며 고정값이 아님.

## 4. 컴파일 — 보드에 업로드하지 않는 단계

원본 파일을 상대 경로로 참조하므로 **내려받은 폴더 전체를 유지해야 됨.** IDE 기본 검증/업로드 버튼만으로는 원본 참조 경로를 찾지 못할 수 있어, 제공된 컴파일 helper를 사용해야 됨.

기존 검증 환경은 Arduino AVR Boards 1.8.8 / Servo 1.3.0이다. 다른 버전을 쓰면 버전과 결과를 별도 기록해야 됨. PowerShell에서 저장소 루트 기준:

```powershell
Set-Location C:\work\arduino_test
$buildDir = Join-Path $env:TEMP 'arduino-test-mega'
& .\arduino\integration\main_aux_sorting\compile.ps1 -BuildPath $buildDir
```

스크립트가 로컬 정책 때문에 차단되면 해당 파일 내용을 확인한 뒤 **이 PowerShell 세션만** 허용하고 다시 실행할 수 있음.

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
& .\arduino\integration\main_aux_sorting\compile.ps1 -BuildPath $buildDir
```

CLI를 자동으로 찾지 못하면 이미 설치된 `arduino-cli.exe`의 경로를 `-CliPath`로 전달해야 됨. 이 helper는 포트 열기·업로드·모터/서보 구동을 수행하지 않음. 검증된 기준 빌드는 Flash 53,292 bytes / 전역 SRAM 6,172 bytes이고 메모리 여유 경고가 있음.

## 5. 업로드와 실제 시험

최신 코드를 Pull했다고 Mega의 펌웨어가 자동으로 바뀌는 것은 아님. 실제 업로드는 현장 담당자가 시작하기로 한 뒤, 구동부 전원·기구·COM 점유 상태를 확인하고 **[인계 문서의 업로드 절차](../ARDUINO_TEST_HANDOFF.md#7-빌드업로드기본-조작)**에 따라 별도로 진행해야 됨.

MFC와 시리얼 모니터는 같은 COM 포트를 동시에 사용할 수 없음. 먼저 상태 조회를 확인하고, 실제 HOME/START/TEST는 [현장 시험표](INT02_HARDWARE_TEST_GUIDE.md)에 따라 진행해야 됨. **현재 S1 배출 중단 문제는 해결 전이므로 정상 수거가 보장되는 코드로 취급하면 안 됨.**

Pull·컴파일 성공, 업로드 성공, 모터/서보의 실제 동작 성공은 각각 따로 기록해야 됨.

## 6. 시험 후 올릴 내용

`arduino_test`에 실제 수정한 통합 시험 파일과 시험 기록만 commit/push하고 팀장에게 변경 파일·이유·설정·실제 결과·남은 문제를 보고해야 됨. 무관한 프로젝트 폴더·개인 경로·로그 원본/실행물·인증 정보를 함께 올리면 안 됨.

이 브랜치는 시험 파일만 남긴 전용 구성임. **브랜치 전체를 main에 병합하면 안 됨.** main 반영은 팀장이 필요한 변경만 검토해 진행해야 됨.
