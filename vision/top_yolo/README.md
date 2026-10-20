# 상부 YOLO 모델 사용 안내

공동 작업: 이성민·홍석민 / 담당 브랜치: `feature/yolo`

## 1. 모델명 — YOLO26n

이 프로젝트는 **YOLO26n(nano) 객체 탐지 모델**을 사용한다. `yolo26n.pt`를 초기 모델로 불러와 MCP3008과 카메라 모듈의 상부 상태를 학습하도록 구성했다. 입력 크기는 **640×640**, 저장된 체크포인트의 Ultralytics 버전은 **8.4.182**다.

| 파일 | 용도 |
| --- | --- |
| `best.pt` | 프로젝트 데이터로 학습한 Ultralytics/PyTorch 모델 |
| `best.onnx` | C++ 등의 추론 환경에서 사용할 수 있도록 내보낸 모델 |
| `train.py` | 데이터 확인 후 YOLO 학습을 실행하는 코드 |
| `dataset/data.yaml` | 데이터 위치와 클래스 순서를 지정하는 설정 |

현재 공유 모델은 최초 업로드 커밋 `e145fa3`의 파일이며, PT 저장 시각은 2026-10-19 17:13 KST다. 이후 사진 두 장의 분할 위치를 수정했지만 모델을 다시 학습하거나 교체한 것은 아니다.

## 2. 학습시킨 케이스와 클래스 순서

제품 전체에 박스를 지정하고 품종과 상부 상태를 클래스로 구분한다. 예를 들어 렌즈 누락은 렌즈 위치만 표시하는 방식이 아니라, 렌즈가 없는 카메라 모듈 전체에 `camera_lens_missing`을 지정한다.

| 클래스 ID | 클래스 이름 | 케이스 | 현재 제출 데이터의 라벨 수 |
| --- | --- | --- | --- |
| 0 | `mcp_normal` | MCP3008 상부 정상 | 40 |
| 1 | `mcp_missing` | MCP3008 상부 라벨 누락 | 0 |
| 2 | `camera_normal` | 카메라 모듈 상부 정상 | 40 |
| 3 | `camera_lens_missing` | 카메라 모듈 렌즈 누락 | 40 |

**현재 제출 데이터에 실제 표본이 있는 케이스는 MCP 정상·카메라 정상·카메라 렌즈 누락의 3가지다.** MCP 라벨 누락은 클래스에는 정의되어 있지만 표본이 없어 해당 케이스를 학습·검증했다고 설명할 수 없다. 위 수량은 제출된 전체 데이터 기준이며 모델 학습 당시 사용한 모든 파일을 독립적으로 재현한 결과는 아니다.

사진과 라벨은 각각 120개이고 train/val/test는 84/24/12개로 구성된다. 사진 두 장의 train/val 위치는 2026-10-20 수정했으며, 같은 분할 폴더 안에서 사진과 라벨의 파일명 대응을 확인했다.

예측 클래스 번호를 이름으로 바꿀 때 위의 **0~3 순서**를 그대로 사용한다. `mcp_missing`은 핀 누락이 아니며, MCP 상부 정상도 핀 검사까지 포함한 최종 PASS를 뜻하지 않는다.

## 3. 사용 방법 — 환경과 개인 PC 경로 설정

아래 명령은 Windows PowerShell에서 `vision/top_yolo` 또는 복사해 둔 `yolo` 폴더를 작업 위치로 열어 실행한다. 이 폴더 안에 `train.py`, `best.pt`, `dataset`이 있어야 한다.

Ultralytics가 없다면 `새 텍스트 문서 (3).txt`에 적힌 다음 명령으로 설치한다. 이 명령은 현재 작업 폴더에 `.venv` 가상환경이 있다는 전제다.

```powershell
.\.venv\Scripts\python.exe -m pip install ultralytics
```

`.venv`가 없다면 Python을 설치한 상태에서 먼저 다음 명령으로 생성한 뒤 위 설치 명령을 실행한다.

```powershell
python -m venv .venv
```

학습 전에 본인 PC의 실제 위치에 맞춰 두 경로를 설정한다. 바탕화면의 `yolo` 폴더를 사용하는 경우 예시는 다음과 같다. 사용자 이름이나 폴더 위치가 다르면 본인 경로로 바꾼다.

`train.py`:

```python
BASE_DIR = Path.home() / "Desktop" / "yolo"
DATASET_DIR = BASE_DIR / "dataset"
DATA_YAML = DATASET_DIR / "data.yaml"
```

`dataset/data.yaml`:

```yaml
path: C:/Users/본인사용자명/Desktop/yolo/dataset

train: images/train
val: images/val
test: images/test

nc: 4
names:
  0: mcp_normal
  1: mcp_missing
  2: camera_normal
  3: camera_lens_missing
```

`본인사용자명`은 실제 Windows 사용자 폴더명으로 바꾼다. 바탕화면이 OneDrive 등 다른 위치로 설정되어 있다면 Python과 YAML 모두 그 실제 위치로 맞춘다. 저장소의 `train.py`와 YAML에는 기존 PC 경로가 남아 있으므로 위 안내에 맞춰 수정해야 한다. 이 문서 작업에서 실제 코드나 YAML을 변경한 것은 아니다.

## 4. 학습할 때 사용하는 코드

실제 학습 코드는 [train.py](train.py)다. 사진·라벨 파일과 클래스 번호를 확인한 다음, CUDA를 사용할 수 있으면 GPU 0번을 사용하고 그렇지 않으면 CPU로 학습한다. 다음은 해당 파일의 모델 로딩·학습 부분을 발췌한 것이다. `DATA_YAML`, `BASE_DIR`, `device`는 그 앞부분에서 설정된다.

```python
from ultralytics import YOLO

model = YOLO("yolo26n.pt")

model.train(
    data=str(DATA_YAML),
    epochs=50,
    imgsz=640,
    batch=4,
    device=device,
    workers=0,
    patience=15,
    project=str(BASE_DIR / "runs" / "detect"),
    name="top_yolo_4classes",
    seed=42
)

print(model.trainer.best)
```

경로와 데이터를 준비한 뒤 전체 스크립트를 실행하는 명령은 다음과 같다.

```powershell
.\.venv\Scripts\python.exe train.py
```

최대 50 epoch로 학습하며 검증 성능 개선이 없는 기간에 따라 조기 종료될 수 있다. 결과는 `BASE_DIR/runs/detect` 아래에 저장되고, 정확한 `best.pt` 위치는 마지막 출력에서 확인한다. 기존 실행 폴더가 있으면 결과 폴더 이름이 달라질 수 있다.

현재 코드는 `yolo26n.pt`에서 새 학습을 시작하는 구성이다. 공유된 `best.pt`를 불러와 이어 학습하는 코드는 아니다. 위 실행 명령은 사용 안내이며 이번 문서 정리 과정에서 새로 학습을 실행하지 않았다.

## 5. C++에서 사용할 수 있게 ONNX로 변환하는 방법

학습한 `.pt`를 **ONNX 형식으로 내보낸 뒤 C++ 추론 라이브러리에서 읽는 방식**이다. Python 코드를 C++ 소스 코드로 변환하는 것은 아니다.

`새 텍스트 문서 (3).txt`에 기록한 원본 변환 명령:

```powershell
.\.venv\Scripts\yolo.exe export model="runs/detect/top_yolo_4classes-2/weights/best.pt" format=onnx imgsz=640
```

위 명령은 해당 학습 결과 경로가 실제로 있을 때 사용한다. 다른 실행 폴더에 저장되었다면 `model=` 뒤를 학습 종료 시 출력된 `best.pt` 경로로 바꾼다.

현재 저장소의 `vision/top_yolo` 폴더에 있는 `best.pt`를 변환하는 경우:

```powershell
.\.venv\Scripts\yolo.exe export model="best.pt" format=onnx imgsz=640
```

변환 결과는 입력 모델과 같은 위치의 `best.onnx`로 저장된다. 기존 동명 파일이 있으면 교체될 수 있다. 저장소에는 이미 변환된 `best.onnx`가 있으므로 현재 파일을 사용하는 경우 다시 변환할 필요는 없다. 변환 도구가 추가 패키지를 요구하면 같은 가상환경에 해당 패키지를 설치한다.

C++에서는 ONNX Runtime 같은 추론 라이브러리로 `best.onnx`를 불러온다. 실제 실행을 위해서는 이미지 전처리, 모델 출력 해석, 좌표 복원, 클래스 ID 매핑 코드가 별도로 필요하다. 이 TOP 폴더에는 C++ 추론 구현이 없으며, 변환 파일의 존재만으로 C++ 실행·정확도가 검증된 것은 아니다.

공식 참고: [Ultralytics ONNX 변환](https://docs.ultralytics.com/integrations/onnx/) · [Export 옵션](https://docs.ultralytics.com/modes/export/)

---

남은 작업은 MCP 라벨 누락 표본 확보, 별도 테스트 평가, 실시간 검사 구현이다. 저장된 학습 지표는 새 환경에서의 독립 평가와 구분한다. [라벨링 안내](../../docs/YOLO_LABELING_GUIDE.md)에는 이전 데이터 분석 기록이 포함되어 있으며, 사진 분할 위치의 현재 수정 상태는 이 README를 따른다. 장비·MFC 연동과 [공통 계약](../../docs/INTERFACES.md)은 담당자와 합의한다.
