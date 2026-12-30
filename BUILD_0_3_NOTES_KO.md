# LOB ANALOG STRIP — BUILD 0.3 작업 메모

## 이번 소스 수정
- EQ 파라미터를 DSP에 연결했습니다: LOW shelf, LOW MID, HIGH MID, HIGH shelf, AIR shelf.
- LOW CUT 선택값(OFF/60/80/120Hz)을 DSP에 연결했습니다.
- EQ GAIN은 0.5dB 단위, Q는 0.05 단위로 조절되도록 파라미터 범위를 정리했습니다.
- 노브의 velocity mode와 drag sensitivity를 조정했습니다.
- OUTPUT GAIN을 실제 출력 신호에 연결했습니다.
- Drive 모듈의 UI와 파라미터를 제거했습니다.
- 기본 창 크기와 모듈 간격을 줄였습니다.
- BLUEY 프로토타입 응답을 1176 기본 응답과 약간 구분했습니다.

## 아직 검증/구현이 필요한 항목
- 이 환경에는 JUCE 의존성 및 macOS AU 빌드 환경이 없어 컴파일과 Logic 검증은 수행하지 못했습니다. 반드시 사용자의 Mac에서 빌드해야 합니다.
- 컴프레서별 VU 미터 UI, OUTPUT VU 미터 UI는 아직 추가되지 않았습니다. DSP 미터 값은 기존 atomic 측정값을 유지합니다.
- 1176 All Buttons In은 현재 프로토타입의 ratio 변경 수준이며, 하드웨어식 비선형 회로 모델은 아닙니다.
- LA-2A와 BLUEY도 하드웨어 복각이 아닌 자체 DSP 근사입니다.
- EQ 계수는 오디오 블록마다 갱신됩니다. 부드러운 자동화/파라미터 스무딩은 다음 단계에서 추가해야 합니다.
- Low-cut slope 선택값은 UI 파라미터로 남아 있지만, 현재 DSP 구현은 단일 2차 하이패스입니다. 18/24dB/oct 구현은 후속 작업입니다.
- AIR는 Nyquist 한계 내의 고역 shelf로 동작하며, 40kHz 신호를 직접 재생하는 기능은 아닙니다.

## 빌드
기존 BUILD 0.2 폴더를 덮어쓰지 말고 별도 폴더에서 CMake configure/build를 수행하세요.
