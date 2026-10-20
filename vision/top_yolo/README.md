# 상부 YOLO 공동 작업·현재 제출물 분석

- 공동 작업: **이성민·홍석민**. 2026-10-19 사용자가 데이터 확보·YOLO 작업을 함께 진행한다고 명확히 했다. 기존6영역에서 홍석민의 TOP 역할과 이성민의 MCU/통합 역할을 없애거나 재배정하는 의미가 아니다.
- 자료 기준: feature/yolo의 e145fa3 원본 업로드. 86a3b14 기준 공통 문서 최신화 후에도 학습 코드·사진·정답·모델245개는 원본과 같다.
- 사용자 설명상 하드웨어 작업 중 홍석민이 진행해 공유한 자료다. 파일별 촬영/라벨링/학습 실행자의 세부 기여·수량은 기록되지 않아 임의 배정하지 않는다.
- 상태: **학습 스크립트·사진120장/정답120개·초기 PT/ONNX 모델과 저장된 학습 기록이 있다. 실시간 검사 앱·MFC/MCU 연동 구현은 별도다.**
- 이번 검토는 정적 분석이다. 학습·추론·카메라/장비 구동·새 패키지 설치를 하지 않았으며 원본 코드·라벨·모델은 수정하지 않았다.

## 어디에 무엇이 있는가

아래 실제 파일은 feature/yolo에 있다. main의 이 README·라벨링 안내가 학습 원본까지 포함한다는 뜻은 아니다.

| 위치 | 하는 일 | 확인 범위 |
| --- | --- | --- |
| train.py | 데이터 짝/행 형식 검사 → GPU/CPU 선택 → YOLO26n 학습 → best 경로 출력 | Python 실행 소스는 이것1개 |
| dataset/data.yaml | 클래스4개와 train/val/test 폴더 정의 | 원본 PC 절대 경로 포함 |
| dataset/images/train,val,test | 촬영 사진 | 총120장, 1280×720, 84/24/12 |
| dataset/labels/train,val,test | 사진별 박스·클래스 정답 | 총120개·각1객체, 두 쌍의 분할 위치 불일치 |
| best.pt | Ultralytics/PyTorch 체크포인트 | 저장된 모델 이름·학습 설정·49행 학습 기록·지표 확인 |
| best.onnx | 내보낸 추론 모델 파일 | 클래스4개·입력640·batch1 등 메타데이터 확인, 실행 미검증 |
| 텍스트 메모1개 | 설치/ONNX export 명령 예시 | train.py의 자동 export 코드가 아님 |

[원본 학습 코드](https://github.com/smlee11-hash/Moble-2nd-Team-Project/blob/e145fa3e50dc10c9fb3362c788824fc294356023/vision/top_yolo/train.py) / [현재 YOLO 자료](https://github.com/smlee11-hash/Moble-2nd-Team-Project/tree/feature/yolo/vision/top_yolo) / [LabelImg 안내와 기존 데이터 문제](../../docs/YOLO_LABELING_GUIDE.md)

## 현재 학습 구조를 쉽게 보면

사진 촬영 → LabelImg에서 제품 전체 박스/클래스 지정 → 사진+정답을 train/val/test로 분리 → data.yaml 지정 → train.py로 초기 YOLO26n 재학습 → best.pt → 별도 명령으로 ONNX 내보내기 구상이다.

실제 업로드의 박스는 누락 부위만 작게 표시하는 방식이 아니라 **제품 전체 외곽에 품종+상부 상태를 붙이는 방식**이다. 예를 들어 camera_lens_missing은 카메라 PCB 전체 박스의 클래스이며 렌즈 위치 좌표 자체를 따로 학습한 클래스가 아니다. MCP 핀 누락은 SIDE OpenCV의 별도 항목이다.

| 번호 | 클래스 | 의미 | 현재 정답 수 |
| --- | --- | --- | --- |
| 0 | mcp_normal | MCP 상부 정상 | 40 |
| 1 | mcp_missing | MCP 상부 라벨 누락 | **0** |
| 2 | camera_normal | 카메라 모듈 상부 정상 | 40 |
| 3 | camera_lens_missing | 카메라 렌즈 누락 샘플 | 40 |

MCP 상부 정상은 핀 정상/최종 PASS가 아니다. MCP에는 좌우 핀 검사가 남아 있으며, 카메라 모듈에는 SIDE가 NOT_REQUIRED다. 이 레시피·품질/불확실·MCU 공정 분기는 현재 train.py에 구현되어 있지 않다.

## train.py가 실제로 하는 일

1. 9~12행: BASE_DIR 아래 dataset/data.yaml을 사용한다. 현재 저장소 위치에서 자동으로 경로를 찾지 않는다.
2. 17~69행: 각 train/val/test 폴더·사진·동일 이름txt 존재, 각 유효 라벨 행5열·클래스0~3을 확인한다. 좌표 범위·의미 오라벨·현재 클래스별 표본 수까지 검사하는 코드는 아니다.
3. 74~79행: CUDA가 가능하면 GPU0, 아니면 CPU를 선택한다.
4. 84행: yolo26n.pt 초기 모델을 불러온다. 이 코드에는 기존 best.pt를 읽어 이어 학습하는 resume 설정이 없다.
5. 89~105행: 최대50epoch, imgsz640, batch4, workers0, patience15, seed42로 학습한다. patience는 검증 개선이 없을 때 조기 종료를 판단하는 설정이다.
6. 110~114행: 저장된 best 모델 경로를 출력한다. 별도 test 분할 평가 호출·실시간 predict·카메라 수집·ONNX export는 이 파일에 없다.

train.py는 최상위에서 학습을 실행하는 스크립트다. 함수형 검사 모듈이나 통합 프로그램의 import 진입점으로 준비된 파일이 아니다. 실제 실행 전 경로·데이터 짝·환경을 정리한다.

## 모델 파일에서 추가로 확인한 근거

학습 코드를 실행하거나 PyTorch 모델을 로드하지 않고 PT의 정적 필드와 ONNX 메타데이터를 읽었다. 저장 필드는 독립 재평가 결과와 구분한다.

| 항목 | 파일에 기록된 내용 | 해석 제한 |
| --- | --- | --- |
| PT 표기 | Ultralytics8.4.182, 2026-10-19 17:13 KST | 현재 PC 설치 버전을 검증한 것이 아님 |
| 학습 설정 | YOLO26n·CPU·최대50epoch·640·batch4·seed42·실행명top_yolo_4classes-2 | 업로드 train.py와 비슷하나 실제 data 경로는 다른 로컬 폴더 |
| 학습 기록 | epoch1~49의49행 | 총 실행/종료 시점과 현재 데이터 전체 사용을 별도 증명하지 않음 |
| 저장 검증 지표 | precision0.99273, recall1.0, mAP50=0.995, mAP50-95=0.9821 | 실제 공정 정확도/독립test 성능이 아니며 MCP 라벨 누락 검증 근거가 아님 |
| ONNX 표기 | 2026-10-19 17:30 KST·Ultralytics8.4.182·task detect·640×640·batch1·클래스4개 | 같은 체크포인트에서 내보낸 정확한 가중치 대응·예측 일치는 실행 대조 전 |

학습/변환 결과물과 학습 기록이 있다는 사실은 확인했다. 현재 업로드의 경로/라벨 문제 때문에 이 모델이 학습되지 않았다고 단정하지 않는다. 반대로 모델 존재/저장 지표만으로 현재 업로드를 재현 가능·4클래스 검증 완료라고 기록하지 않는다.

## 정리할 문제와 남은 개발

1. **MCP 라벨 누락 표본0장:** 정상/누락 샘플 기준을 맞추고 신규 촬영·라벨링·별도 평가 표본을 확보한다. 현재 높은 저장 지표로 이 항목을 검증했다고 설명하지 않는다.
2. **사진 두 장의 라벨이 train/val 반대 위치:** 상세 이름은 라벨링 안내에 있다. 현재 업로드 그대로는 train.py의 동일 이름 사전 검사에서 실패한다. 라벨의 사진 대응은 유지하고 폴더만 확인해 정리할 대상이다.
3. **재현 경로/환경:** 코드·YAML은 개인 절대 경로이며 모델 내부 데이터 경로도 업로드 스크립트와 다르다. 실행한 데이터/모델 버전·의존성·명령·결과를 기록해야 한다. 모델의 버전 표기는 requirements 파일을 대신하지 않는다.
4. **평가:** 별도 results.csv·혼동행렬·test 실행 코드/기록은 제출물에 없다. 내장 기록은 있으므로 "학습 지표 전무"와 구분하고, 새 제품/조명/촬영 조건과 mcp_missing 포함 여부를 명시해 평가한다.
5. **실시간 검사:** 사진/프레임 입력 → 박스/클래스/점수 → TOP 항목 결과·품종·불확실·inspection_id/모델 버전 반환은 이후 구현할 부분이다. MFC/MCU/Flask·장비 출력 코드도 여기에 없다. 임의 임계값·통신 규격을 이번에 확정하지 않는다.

권장 다음 순서는 공동 클래스/샘플 기준 확인 → 부족한 표본과 새 촬영 세트 분담 → 이름/클래스/박스·분할 검수 → 경로/환경 재현 정리 → 재학습·별도 평가 → 실제 검사 호출 계약이다. 개별 사람에게 어느 클래스를 전담시킬지는 아직 정하지 않는다.

## 공동 작업 보고 양식

| 날짜·사람 | 작업 종류 | 사진/라벨 세트·수량 | 학습 실행명·모델/데이터 버전 | 실제 검증·문제·다음 작업 |
| --- | --- | --- | --- | --- |
| 미기록 | 촬영/라벨링/검수/학습/export 중 실제 수행 | 파일 범위와 수량 | 수행한 경우만 기록 | 실제 확인과 미확인을 구분 |

본인 작업 브랜치·커밋·변경·실행법·검증/미검증을 팀장에게 보고하고 PR/병합은 팀장 검토 원칙을 따른다. 두 공동 작업자의 파일 세트/공유 방식은 합의 후 기록하며 main·다른 사람 이력을 임의로 덮어쓰지 않는다. [공통 계약](../../docs/INTERFACES.md)은 영향 담당자와 합의한다.

## 공식 참고

- [Ultralytics 학습 인자](https://docs.ultralytics.com/modes/train/)
- [YOLO26n 모델](https://docs.ultralytics.com/models/yolo26/)
- [모델 내보내기](https://docs.ultralytics.com/modes/export/)

## 모델 버전·클래스 순서·사용 방법

### 모델 버전

현재 공유한 모델은 **YOLO26n(nano) 기반 객체 탐지 모델**이다. `train.py`에서 `yolo26n.pt`를 불러와 제품의 상부 상태 4개 클래스를 학습하도록 구성했다. `best.pt`에 기록된 Ultralytics 버전은 **8.4.182**, 저장 시각은 **2026-10-19 17:13 KST**, 학습 실행명은 `top_yolo_4classes-2`다. 입력 이미지 크기 설정은 **640×640**이다.

`best.pt`는 Python/Ultralytics에서 사용할 체크포인트이고, `best.onnx`는 C++ 등의 추론 환경에서 불러오기 위해 내보낸 모델이다. 현재 모델 파일의 저장소 기준 버전은 최초 업로드 커밋 `e145fa3`이다. 별도의 v1/v2 버전명은 아직 정하지 않았으므로 모델을 전달할 때 파일명과 커밋을 함께 기록한다. Ultralytics 버전은 라이브러리 버전이며 모델 파일의 개정 번호와는 다르다.

### 클래스 순서

`dataset/data.yaml`과 `best.pt`의 클래스 순서는 다음과 같다. Python 또는 C++에서 예측 결과의 클래스 번호를 이름으로 바꿀 때 **0부터 시작하는 이 순서를 그대로 사용**한다.

| 클래스 ID | 클래스 이름 | 의미 |
| --- | --- | --- |
| 0 | `mcp_normal` | MCP3008 상부 정상 |
| 1 | `mcp_missing` | MCP3008 상부 라벨 누락 |
| 2 | `camera_normal` | 카메라 모듈 상부 정상 |
| 3 | `camera_lens_missing` | 카메라 모듈 렌즈 누락 |

`mcp_missing`은 핀 누락 클래스가 아니다. MCP 핀 검사는 별도의 SIDE 검사 대상이며, 상부 정상만으로 제품 전체 PASS를 확정하지 않는다. 현재 제출된 라벨에는 클래스 1 표본이 없으므로 클래스가 정의돼 있다는 사실과 해당 불량의 검출 성능이 검증됐다는 사실을 구분해야 한다.

### Ultralytics가 없을 때 설치하기

아래 명령은 **Windows PowerShell에서 저장소의 `vision/top_yolo` 폴더로 이동한 뒤** 실행하는 예시다. Python이 설치되어 있어야 하며, `.venv`가 없다면 먼저 가상환경을 만든다. 이미 해당 위치에 가상환경이 있으면 생성 명령은 생략한다.

```powershell
python -m venv .venv
```

`새 텍스트 문서 (3).txt`에 적어 둔 설치 명령은 다음과 같다. 가상환경 안의 Python으로 설치하므로 다른 Python 환경에 잘못 설치되는 것을 피할 수 있다.

```powershell
.\.venv\Scripts\python.exe -m pip install ultralytics
```

위 원본 명령은 버전을 지정하지 않는다. 공유 모델에 기록된 Ultralytics 버전으로 맞추려면 설치 명령을 다음처럼 사용한다. Python·PyTorch·CUDA 등 전체 환경의 호환성과 동일한 추론 결과까지 보장하는 고정 환경 명세는 아직 없다.

```powershell
.\.venv\Scripts\python.exe -m pip install "ultralytics==8.4.182"
.\.venv\Scripts\python.exe -c "import ultralytics; print(ultralytics.__version__)"
```

### 저장된 모델로 이미지 추론하기

이미 학습한 `best.pt`를 사용하려면 `train.py`를 다시 실행할 필요 없이 다음처럼 추론 명령을 사용한다. `source`에는 확인할 이미지의 실제 경로를 넣는다. 아래 예시는 저장소의 테스트 이미지 폴더를 입력으로 사용한다.

```powershell
.\.venv\Scripts\yolo.exe predict model="best.pt" source="dataset/images/test" imgsz=640 save=True
```

예측 결과의 저장 위치는 명령 실행 후 터미널에 표시된다. 이 명령은 예측을 확인하는 용도이며 정확도 평가 완료를 뜻하지 않는다. 재학습이 필요하면 먼저 `train.py`의 `BASE_DIR`와 `dataset/data.yaml`의 `path`를 실제 작업 폴더에 맞추고, 앞서 설명한 사진·라벨 두 쌍의 분할 위치 문제도 정리한 뒤 실행한다.

```powershell
.\.venv\Scripts\python.exe train.py
```

### C++에서 사용할 ONNX로 변환하기

C++용 변환은 Python 코드를 C++ 소스로 바꾸는 작업이 아니라, 학습한 `.pt` 모델을 C++ 추론 라이브러리에서 읽을 수 있는 **ONNX 형식으로 내보내는 작업**이다. `새 텍스트 문서 (3).txt`의 원본 명령은 다음과 같다.

```powershell
.\.venv\Scripts\yolo.exe export model="runs/detect/top_yolo_4classes-2/weights/best.pt" format=onnx imgsz=640
```

이 경로는 해당 학습 실행 결과가 로컬에 있을 때 사용하는 경로다. `runs` 폴더는 현재 공유 자료에 포함되지 않았으므로 **저장소에 올라간 모델을 변환하려면** `vision/top_yolo`에서 다음 명령을 사용한다.

```powershell
.\.venv\Scripts\yolo.exe export model="best.pt" format=onnx imgsz=640
```

변환에 필요한 추가 의존성 설치를 요구하면 오류/안내에 표시된 패키지를 같은 가상환경에 설치한 뒤 다시 실행한다. 결과는 입력 모델과 같은 위치의 `best.onnx`로 생성되며 기존 동명 파일이 있으면 교체될 수 있다. 저장소에는 이미 `best.onnx`가 있으므로 현재 모델을 사용하는 경우 매번 다시 변환할 필요는 없다.

C++ 프로그램에서는 ONNX Runtime 같은 ONNX 추론 라이브러리로 `best.onnx`를 불러온다. C++ 추론 자체에는 Python의 Ultralytics 설치가 필요하지 않지만, C++용 런타임 설정과 이미지 전처리·출력 해석 코드는 별도로 필요하다. 입력 크기, 색상/정규화, 출력 텐서 구조, 좌표 복원 방식 및 위 클래스 순서를 실제 모델에 맞춰 확인해야 한다. 이 폴더에는 C++ 추론 구현이 포함되어 있지 않으며, 이번 README 보완에서 설치·추론·재변환·C++ 실행을 새로 시험하지는 않았다.

변환 옵션의 공식 설명은 [Ultralytics Export](https://docs.ultralytics.com/modes/export/)와 [ONNX 연동 안내](https://docs.ultralytics.com/integrations/onnx/)를 참고한다.
