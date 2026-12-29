# LOB ANALOG STRIP — JUCE 8 Prototype

## 포함 내용
- JUCE 8 / C++17 / CMake 프로젝트
- AU, VST3, Standalone 빌드 타깃
- APVTS 파라미터 및 상태 저장/복원
- 3개의 독립 컴프레서 슬롯과 모델 선택 파라미터
- 컴프레서 슬롯별 IN / OUT / GR 미터 데이터
- 각 컴프레서 슬롯별 DELTA 모니터 파라미터
- EQ용 Neve 모델, Low Cut 60/80/120Hz, 기울기 선택, 5개 밴드 및 AIR 40K 파라미터
- 다크 랙 스타일의 초기 UI 프레임

## 빌드
JUCE 8.0.6을 CMake FetchContent로 가져옵니다. 최초 configure/build 시 인터넷 연결이 필요합니다.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

macOS에서는 Xcode Command Line Tools와 CMake가 필요합니다.

## 현재 단계의 제한
이 코드는 전체 제품의 첫 번째 골격입니다. 현재 UI는 랙 레이아웃 프레임이며 노브/스위치의 실제 파라미터 연결은 아직 진행 전입니다. DSP도 완성된 아날로그 모델이 아닙니다.

- 1176 / LA-2A / Bluey는 현재 공통 프로토타입 압축 엔진에 서로 다른 기본 동작을 적용한 단계이며, 회로 수준 모델링은 후속 구현 대상입니다.
- EQ 파라미터는 APVTS에 등록되어 있지만, 필터 계수 및 밴드별 실제 오디오 처리 연결은 다음 단계에서 구현해야 합니다.
- Tube Preamp, Drive, Output gain의 파라미터도 현재 UI/DSP 경로에 완전히 연결되지 않았습니다.
- Analyzer FFT, Pre/Post, Freeze, Peak Hold는 아직 구현되지 않았습니다.
- Compressor DELTA는 현재 슬롯별 입력-출력 차이를 출력하는 기초 동작입니다. EQ DELTA는 아직 연결되지 않았습니다.
- 0-sample latency는 구조 목표이며, 최종 빌드에서 플러그인 호스트 측정이 필요합니다.

이 상태를 완성품으로 사용하지 말고, 다음 단계에서 DSP와 UI를 기능별로 완성하고 검증해야 합니다.
