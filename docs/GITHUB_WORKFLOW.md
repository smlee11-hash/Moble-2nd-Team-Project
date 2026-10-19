# GitHub 팀 협업 사용법

- 팀 저장소: [smlee11-hash/Moble-2nd-Team-Project](https://github.com/smlee11-hash/Moble-2nd-Team-Project), **Private**.
- 아래 URL과 main·feature6개는 실제 원격 존재/추적 설정 확인 후 작성했다.
- 각자 자기 브랜치에서 작업하고 PR을 올린다. 팀장 이성민이 하나씩 검토해 main에 병합한다. 브랜치를 삭제하지 않는다.

## 1. 용어

| 용어 | 쉬운 뜻 |
| --- | --- |
| Repository | 팀 프로젝트 파일과 변경 기록을 보관하는 저장 공간 |
| Clone | GitHub 저장소를 내 PC에 처음 내려받기 |
| Branch | 다른 작업과 분리해 내 변경을 기록하는 공간. 폴더 복사본을 따로 만드는 것은 아님 |
| Commit | 선택한 파일의 변경을 내 PC Git 기록으로 남기기 |
| Push | 내 PC 커밋을 GitHub에 올리기 |
| Pull | 원격 변경을 가져와 현재 로컬 브랜치에 반영하기. 현재 브랜치가 무엇인지 먼저 확인 |
| Pull Request(PR) | 내 브랜치 변경을 main에 합쳐 달라는 검토 요청 |
| Merge | 두 브랜치의 변경 기록을 합치기 |

Commit만 하면 GitHub에 올라가지 않는다. Push해도 main으로 자동 합쳐지지 않는다. 팀장은 PR을 검토한 뒤 병합한다.

## 2. 내 담당 브랜치

| 사람 | 자기 브랜치 | 기본 작업 위치 |
| --- | --- | --- |
| 이성민 | feature/arduino | arduino/, 통합 |
| 양승희 | feature/mfc | mfc/ |
| 조민경 | feature/sorting | sorting/ |
| 홍석민 | feature/yolo | vision/top_yolo/ |
| 우지훈 | feature/opencv | vision/camera/, vision/side_opencv/ |
| 김승환 | feature/flask | server/flask_app/, server/database/ |

아래 명령은 **양승희의 feature/mfc 예시**다. 다른 사람은 모든 feature/mfc를 표의 자기 브랜치로 바꾸고, stage할 파일도 자기 실제 수정 파일로 바꾼다. main에서 개발하지 않는다.

## 3. 최초 설정: 계정 → 초대 → Clone → 자기 브랜치

1. 각자 GitHub 계정을 준비하고 정확한 사용자명을 팀장에게 전달한다. 현재는 사용자명 미제공으로 아무도 초대하지 않았다.
2. 팀장이 계정 확인 후 보낸 저장소 Collaborator 초대를 수락한다. 로그인한 브라우저에서 위 Private 저장소가 열리는지 확인한다. 계정 비밀번호/토큰을 소스·문서·채팅 명령에 적지 않는다.
3. PC의 Git과 VS Code 또는 사용하는 편집기를 준비한다. 이번 구축에서 팀원 PC에 도구를 설치하지 않았다. GitHub 웹 로그인과 Git의 clone/push 인증은 별도일 수 있으며 로그인 창에서 본인 계정으로 인증한다.
4. Git 커밋 이름·이메일은 자기 계정을 사용한다. GitHub Settings → Emails에서 자기 noreply 주소를 확인해 커밋 설정에 사용하면 개인 이메일 노출을 줄일 수 있다. 팀장 계정 정보를 복사하지 않는다.
5. 프로젝트를 둘 부모 폴더에서 아래를 실행한다. 기존 개인 Project2 폴더 안에 중첩 clone하지 않는다. 같은 이름의 폴더가 이미 있으면 덮어쓰지 않는다.

~~~powershell
git clone https://github.com/smlee11-hash/Moble-2nd-Team-Project.git
cd Moble-2nd-Team-Project
git switch --track origin/feature/mfc
git branch --show-current
git status
~~~

첫 clone 후 한 번 쓰는 switch --track 명령이다. 이미 로컬 feature/mfc가 있으면 git switch feature/mfc만 사용한다. 마지막 브랜치가 feature/mfc인지 확인하고 편집한다. **main이면 작업을 시작하지 않는다.**

VS Code에서는 Clone Repository에 실제 URL 입력 → 폴더 열기 → 왼쪽 아래 브랜치 이름 클릭 → origin/본인 브랜치 선택으로도 가능하다. Codex도 이 새 프로젝트 폴더와 본인 feature를 선택해 사용하고, AGENTS.md를 먼저 읽게 한다. 앱 연결만으로 Private 권한이 생기지는 않는다.

## 4. 작업 시작과 최신 main 반영

미커밋 변경이 없는 상태에서 본인 브랜치인지 확인한다. 팀 작업을 받기 전에 자기 브랜치의 원격 변경과 main을 순서대로 가져온다.

~~~powershell
git switch feature/mfc
git branch --show-current
git status
git fetch origin
git pull --ff-only
git merge origin/main
~~~

pull --ff-only는 현재 자기 브랜치가 추적하는 origin/feature/mfc를 받는다. 다른 팀원의 통합 변경은 이어서 merge origin/main으로 받는다. main으로 switch해서 코드를 작성하는 절차가 아니다. 충돌이나 fast-forward 실패가 나면 강제 push/reset하지 말고 팀장·영향 담당자와 확인한다.

## 5. 담당 폴더 작업 → 변경 확인 → Commit

프로그램·문서를 수정하고 가능한 컴파일/실행을 한다. 다른 담당 영역이 필요하면 먼저 협의한다. 장비 시험은 핀·전원·조건을 확인하고 수동 코드와 AUTO를 구분한다. 실행하지 않은 것은 사유를 남긴다.

~~~powershell
git branch --show-current
git status
git diff
~~~

브랜치/변경 파일을 먼저 확인한다. 아래 stage는 수정 파일이 mfc/README.md일 때의 예시다. 실제로 올릴 파일을 명시하고 무조건 전체 폴더를 stage하지 않는다.

~~~powershell
git add -- mfc/README.md
git diff --cached
git diff --cached --check
git commit -m "Document MFC setup and verification"
~~~

VS Code Source Control에서 파일별 diff 확인 → 필요한 파일만 +로 Stage → 메시지 입력 → Commit도 가능하다. 커밋 전 비밀정보·개인경로·가상환경·모델/운영 DB·다른 담당 무관한 변경이 없는지 본다. 각 폴더 README 실행 안내와 PROJECT_STATUS의 해당 담당 상태를 실제 결과로 갱신한다.

## 6. Push → PR

~~~powershell
git branch --show-current
git push origin feature/mfc
git fetch origin
git log --oneline origin/main..HEAD
git diff --stat origin/main...HEAD
~~~

GitHub 자기 브랜치에 변경이 올라갔는지 확인한다. main과 비교해 이미 병합한 변경이 중복되지 않는지 본다. diff가 없으면 새로 병합할 변경도 없다.

저장소 Pull requests → New pull request → **base: main / compare: feature/mfc** → Files changed 확인 → 템플릿 작성 → Create pull request를 선택한다. 제목은 바뀐 기능/문제를 구체적으로 적고, 실제 시험·미시험·공통 계약/DB 영향·다른 담당 협의와 하루보고4항목을 남긴다.

기존 PR이 열려 있으면 같은 브랜치에 새 커밋을 push하면 PR이 갱신된다. 같은 변경으로 PR을 여러 개 만들지 않는다. PR 작성자가 스스로 main에 바로 병합하지 않는다.

## 7. 팀장 검토·병합

팀장 이성민이 한 PR씩 diff·실행/컴파일 근거·공통 계약/DB 영향·2종/6경로·민감정보를 검토한다. 필요하면 작성자에게 수정 요청하고, 작성자가 자기 브랜치에서 고쳐 push한다. 충돌은 영향 담당자와 협의해 자기 브랜치에서 해결한다.

팀장은 **Create a merge commit**으로 병합한다. main에서 필요 실행/통합 확인 후 다음 PR을 본다. 자기 PR은 GitHub 자가승인이 불가능하므로 가능한 팀원 검토를 받는다. 없는 필수 승인/CI 규칙으로 병합을 잠그지 않는다. 전 브랜치 자동 일괄 병합은 사용하지 않는다.

## 8. 병합 후 같은 브랜치로 계속 작업

브랜치를 삭제하지 않는다. 자기 작업이 커밋된 깨끗한 상태에서 최신 main을 받는다.

~~~powershell
git switch feature/mfc
git fetch origin
git pull --ff-only
git merge origin/main
git push origin feature/mfc
git status
~~~

이후 같은 브랜치에서 다음 작업을 한다. merge commit 병합과 main→feature 동기화로 기존 이력을 연결한다. 공유 브랜치를 rebase하거나 force push하지 않는다. 다음 PR에서 log/diff를 다시 확인한다.

팀장이 로컬 main을 통합 시험용으로 갱신할 때만 깨끗한 상태에서 git switch main / git pull --ff-only origin main을 사용한다. main에서 개발/커밋/push하지 않고, 시험 후 자기 feature/arduino로 돌아가 최신 main을 merge한다.

## 9. 실수/오류 대응

- main에서 실수로 편집: push/commit하지 말고 git status로 확인한다. 자기 feature로 전환 가능한지 확인하고 Git이 막으면 팀장과 해결한다. reset --hard로 작업을 지우지 않는다.
- push 거부: 자기 브랜치·권한·인증과 원격 변경을 확인한다. --force로 해결하지 않는다.
- 충돌: 내용과 담당자를 확인해 자기 브랜치에서 해결·컴파일/실행 후 관련 파일만 commit/push한다. 불명확한 변경을 한쪽 통째로 덮지 않는다.
- Private 저장소 404/인증 실패: 초대 수락·로그인 계정·URL·Git 인증을 확인한다. 저장소를 Public으로 바꾸지 않는다.
- 잘못된 비밀정보를 올림: 채팅에 값을 복사하지 말고 즉시 팀장에게 알린다. 노출 자격증명 무효화와 이력 처리 방법은 별도 협의한다.

## 10. 실제 GitHub 설정과 제한

- 적용: Private, 기본 main, merge commit 허용, squash/rebase merge 불허, 자동 병합 끔, 병합 후 브랜치 자동 삭제 끔.
- **미적용:** main 보호/직접 push·force push·삭제 차단. 새 저장소 보호 조회에서도 GitHub가403과 Pro 업그레이드 필요를 반환했다. 공개/유료 전환은 하지 않았다.
- 따라서 main 직접/강제 push 금지와 팀장만 병합은 현재 **팀 운영 규칙**이다. 서버 강제나 담당자별 전용 브랜치 접근 제한이 적용됐다고 보장하지 않는다. 팀원 모두 지켜야 한다.
- 팀원 사용자명을 받아 계정별 초대·접근을 확인한 뒤 사용한다. 초대 절차·하루보고/공통 계약 변경은 [TEAM_MANAGEMENT](TEAM_MANAGEMENT.md)를 따른다.

공식 참고: [보호 브랜치 지원](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-protected-branches/about-protected-branches), [병합 방식과 장기 브랜치](https://docs.github.com/en/pull-requests/reference/pull-request-merges), [브랜치 자동 삭제 설정](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/configuring-pull-request-merges/managing-the-automatic-deletion-of-branches).
