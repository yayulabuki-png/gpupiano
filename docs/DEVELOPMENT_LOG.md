# Gameand / GPUPiano — 통합 개발·연구·검증 일지

> **절대 판정 원칙:** 최종본 완성 및 사용자 청취 승인 전까지 모든 빌드·개발 사례·테스트·중간 산출물은 예외 없이 실패다.

## 1. 프로젝트 목표와 변경 불가 조건

- Windows x64 Standalone + VST3, sample-free physical modeling only.
- GitHub Actions Windows/MSVC only for acceptance builds.
- No samples, SF2, wavetables, IR, FM, artificial harmonics, or gain/EQ masking.
- Physical scale parameters → dispersion; never MIDI → µ/T reverse solve.
- Moving bridge termination only; no fixed-fixed + 0.92L pickup.
- One shared hammer per course; Stulov hereditary felt is the target.

## 2. Gates A–F

(동일: A 현/코스 → B 해머/펠트 → C 브리지 → D 향판/방사 → E processBlock → F 청취)

## 3. 연구 문헌

[RESEARCH.md](RESEARCH.md) 참조.

## 4. 설계·구현 연혁

### 2026-12-16 — 저장소 시드 + 모달 스캐폴딩

- 문서 전체 시드.
- `CoupledPianoCourse` 기본 모달 엔진 구현 (강성현 분산, 공유 해머, rate-dependent 펠트 PROVISIONAL, 단순 브리지 오실레이터 PROVISIONAL).
- `PianoScale` 88키 테이블: 문헌 기반 order-of-magnitude 값. **측정 데이터가 아니며 PROVISIONAL**.
- Gate A 테스트: 주파수, 비조화성 방향, 에너지 유한성, 레지스터 스모크.
- Windows MSVC Actions 워크플로 추가.
- **판정: FAILED**. 실제 이동 종단·에너지 수지·측정 스케일·향판·JUCE 경로 없음.

## 5. 빌드 일지

| 항목 | 결과 | 판정 |
|------|------|------|
| 문서·스켈레톤 시드 | 코드 존재 | FAILED |
| 모달 엔진 + Gate A + CI 워크플로 | CI 결과 대기 | FAILED |

## 6. 알려진 문제

1. 스케일 테이블이 측정값이 아님.
2. 브리지가 측정 어드미턴스가 아닌 임시 오실레이터.
3. 펠트가 Stulov 히스테리시스가 아닌 rate-dependent 근사.
4. 향판/방사 없음.
5. JUCE processBlock 경로 없음.
6. 이산 에너지 수지 증명 없음.

## 7. 다음 작업

1. 첫 Windows CI 로그에서 Gate A 수치 기록.
2. 측정 스케일 데이터 확보 시 교체.
3. Gate B (Stulov) / Gate C (moving termination + energy) 순차 구현.
