# Gemini T-26 검수 리포트 — 18장 「동쪽 길」 (31~35화, S398 + S400 / T-24 수레 연동)

- **검수 대상 커밋:** `b1f7891e` (Opus S398, 18장 `east_road` 포팅), `5c3a2c66` / `722c9eb0` (Grok T-24 `AMemoriaCart`), `84c003e1` (Opus S400, T-24 수레 연동 + T-23 Nit 반영)
- **검수 기준 브랜치:** `gemini/memoria-review` (머지 커밋 `88348bc0`, `claude/s366-upgrade` `84c003e1` 기반)
- **검수 범위:** 10개 원고 씬(`ms_east_*`, 총 255행), `HANDMADE['east_road']`·`MANUSCRIPT['east_road']`, `AMemoriaChapterPresentation::EastRoadCart` 및 `AMemoriaCart`, 퀘스트·목표·한국어 문자열·`S398_REVIEW.md`, T-23 Nit 반영 여부, `Saved/Validation/S398East/` 및 `Saved/Validation/S399Cart/` 실캡처 육안 검수

---

## 1. 종합 판정

**PASS (원고 충실도·연출·CG·T-23 Nit 모두 통과 / 수레·카메라 소규모 개선점 2건 신규 발견 + T-27 기추적 4건 확인)**

- **Critical:** 0건
- **Major:** 0건
- **Minor:** 2건 신규 발견 (북향 주행 및 하차 후 탑다운 카메라 90° 회전 잔류, 마당 구간 수레-난간 클리핑) + 4건 기추적(Round 9 T-27에 이미 배정됨: 수레 머티리얼 과명도, 말/마부 각진 형태, 탑승자 3인 일렬 겹침, 흉터 남자 `traveler` 기본 외형)
- **Nit:** 3건 (영문 용어 미세 불일치 1건, 서술 중 직전 화자 초상화 유지 확인 1건, 넷째 마일 쉼터 탑승 유지 1건)

---

## 2. 18장 핵심 체크리스트 검수 결과

| 항목 | 원고 기준 (최종본 31~35화) | 구현 위치 및 실캡처 확인 | 판정 |
|---|---|---|---|
| **0.3도 2회 등장** | 31화 K-7 보고서("0.3도였다.", 직각자 집지 않음) + 33화 흑요석 패널("0.3도였다.", 정/쐐기·레버·종 모두 손대지 않음) | `ms_east_report:2208, 2211` (`S398PointThree.png`), `ms_east_panel:2359, 2361, 2363, 2365` | **PASS** |
| **텔로스 (31화)** | 무대사 서술 전용, 25년 서랍 밑 받쳐 열기, 황동 인장·유리 펜촉·짙은 녹색 밀랍 봉인 미개봉 | `ms_east_telos:2181~2196` (`S398Drawer.png`) — 화자 0행, 대사 0줄 | **PASS** |
| **마부 (32·34·35화)** | 무명(`마부`), 초상화 없음(`nullptr`), 원고 정확히 6대사 | 1) `"말 못 해."`(2249) 2) `"여덟째 마일 마당."`(2257) 3) `"두드려."`(2261) 4) `"둘째 마일에서 봤어. 아직 동쪽으로 가고 있어."`(2383) 5) `"마당까지."`(2391) 6) `"타."`(2437) (`S398CantSay.png`, `S398DriverTurns.png`) | **PASS** |
| **회색 코트의 남자 (35화)** | 무명, 대사 0줄, 초상화 없음, 왼쪽 눈썹~눈가~콧등~광대뼈 위 옅은 옛 흉터, 차분한 눈, 먼저 시선 거둠 | `ms_east_yard:2410~2416, 2428` (`S398Scar.png`), `ms_east_onward:2452` — 이름·대사·초상화 일절 없음 | **PASS** |
| **아렐 칼자루 접촉 / 발도 금지** | 오른손 엄지 둘째 홈 걸림·가운뎃손가락 벌어짐, 검은 칼집 안에서 뽑지 않음 | `ms_east_yard:2413, 2416("칼은 검은 칼집 안에 있었다."), 2417` | **PASS** |
| **마지막 문장** | `"수레는 동쪽 길로 올라섰다."` | `ms_east_onward:2454` (`S398OntoTheRoad.png`) | **PASS** |
| **CG / 배경 규칙** | 전 구간 `Dark` 기본, 카이로스 자기 방(아르케인 외곽)에서만 `Unsent`(`ch14_unsent_incident_report.png`) | `ms_east_report:2199` (`S398KairosRoom.png`) 및 `ms_east_panel:2366~2367` (`S398KairosBack.png`, 정렬실 구간은 `Dark` `S398SilenceUnderBreath.png`) | **PASS** |
| **맵·이정표·초소·마당** | 서→동: 1·2·3마일 돌, 낮은 밭담, 4마일 굽이+나무, 7마일 불 꺼진 초소, 비탈 위 8마일 마당(문 없는 창고·난간·마른 물받이 통·벤치·다른 수레 3대) | `HANDMADE['east_road']`, `MANUSCRIPT['east_road']`, `MemoriaChapterEnvironment.cpp` — 모든 지형·소품·단서(`clue_east_trough`)·NPC 4인(`ch18_post` 게이트) 일치 | **PASS** |
| **퀘스트·목표·한국어 UI** | 18장 메인 스텝 3종 + 다음 장 예고, 8단계 내비 목표, 완료 카드 `"여덟째 마일 마당"` | `MemoriaManuscript.cpp:157~161`, `MemoriaNavigationGoal.cpp:52~62`, `MemoriaChapterMap.cpp:177~182` (`S398OnEast.png`) | **PASS** |
| **T-23 Nit 검증 (`84c003e1`)** | 1) `"Her feelings board."` → `"Her emotion board."` 2) 토비아스 대독 인용부호 `'누가 먼저 찾을지 기다리지 마라.'` | `MemoriaManuscriptScenes.cpp:1866`, `1876` 모두 반영 확인 | **PASS** |

---

## 3. 수레 탑승 연동 (`AMemoriaCart` + `EastRoadCart`) 및 실캡처 검수

### 3.1 주행·상태 전이 로직 (`MemoriaChapterPresentation.cpp:505~529`, `MemoriaCart.cpp`)
- **배치 및 구간 전이:**
  - `begin`: `ch18_cart` 미달성 시 둘째 마일 `(10.2, 12)`에 수레 스폰.
  - **1구간 (`ms_east_cart` 종료):** `Board()` → `(10.2, 12) → (11.5, 11.6) → (13, 11.5) → (14.5, 10.5)`. 셋째 마일(`ms_east_third_mile`) 통과 후 넷째 마일 굽이(`ms_east_rest`) 트리거 내부에 정차.
  - **2구간 (`ms_east_rest` 종료):** `(14.5, 10.5) → (14.5, 8.5) → (17.9, 8.5)`. 이동 중 `ms_east_panel`(33화) 재생 후 일곱째 마일 초소(`ms_east_post`) 트리거 내부에 정차.
  - **마부 회전 (`start:ms_east_post` / `ms_east_post` 종료):** 초소 씬 시작 시 `TurnDriverTowardBed()`(상체·후드 180° 회전), 종료 시 `TurnDriverAhead()` 복귀 후 **3구간** `(17.9, 8.5) → (19.5, 8.5) → (19.5, 6.6)` 주행.
  - **하차 및 4구간 (`ms_east_yard` / `ms_east_onward` 종료):** 마당 씬 종료 시 `GetDown()` 하차 → 출구 트리거 `ms_east_onward` 종료 시 재탑승(`Board()`) + `(19.5, 6.6) → (19.5, 3.5) → (23.4, 3.5)` 동쪽 출구 주행.
  - **세이브 로드 폴백:** 탑승 이후 세이브 로드 시 수레 없이 도보 진행 가능하도록 안전하게 분기됨.
- 로직상 교착이나 트리거 누락은 없으며, `Leg` 헬퍼가 `bRiding == true`일 때 `SetRoute()`의 `ConsumeRouteProgress()`로 바로 주행을 이어받고, `bRiding == false`(하차 후 4구간)일 때 `Board()`로 재탑승하는 구조도 깔끔함.

### 3.2 실캡처 육안 검수 — 신규 발견 Minor 2건

1. **[Minor-A] 북향 구간 주행 및 마당 하차(`GetDown`) 후 탑다운 카메라 90° 회전 잔류**
   - **증거 캡처:** `S398Post.png` vs `S398Yard.png` · `S398Complete.png` vs `S398OnEast.png`
   - **관찰 내용:** `S398FirstMile.png`, `S398Riding.png`, `S398Post.png`에서는 카메라가 북쪽을 위로 두고 동쪽을 오른쪽으로 정상 정렬(그림자 우상향, 7마일 초소가 화면 하단, 나무가 좌측). 그러나 3구간에서 수레가 북쪽 `(19.5, 8.5) → (19.5, 6.6)`으로 90° 좌회전한 뒤 하차한 `S398Yard.png`와 4구간 초반 `S398Complete.png`에서는 **전체 화면이 시계 방향으로 90° 돌아가 있음**(그림자 우하향, 7마일 초소가 좌측, 나무가 상단, 마당이 우하단). 재탑승 후 동쪽으로 꺾은 `S398OnEast.png`에 이르러서야 카메라가 원복됨.
   - **원인 추정:** `AMemoriaCart::Board()`가 `Pawn->AttachToComponent(SeatArrel, FAttachmentTransformRules::SnapToTargetNotIncludingScale)`로 폰 회전을 수레 회전과 동기화하고, `AMemoriaCart::GetDown()`이 `KeepWorldTransform`으로 분리하면서 폰(및 카메라 스프링암)의 Yaw를 `FRotator::ZeroRotator`로 복원하지 않음.
   - **권장 수정:** 탑다운 필드 카메라(SpringArm)가 Pawn Yaw를 상속하지 않도록 고정하거나(`SetUsingAbsoluteRotation(true)`), `GetDown()` 시 `Pawn->SetActorRotation(FRotator::ZeroRotator)` 복원(그리고 주행 중 카메라 회전 자체를 막으려면 SpringArm 절대 회전 쪽이 가장 깔끔함).

2. **[Minor-B] 마당 진입·출발 구간 수레 전장(~5.8m)과 목재 난간(`R`)·마당 동선 클리핑**
   - **증거 캡처:** `S398Yard.png`, `S398OnEast.png`
   - **관찰 내용:** `AMemoriaCart`의 전장이 루트 기준 뒤 `-190cm`~말 머리 앞 `+387cm`(약 5.8m)로 길어서, `S398Yard.png`(북향 정차 `(19.5, 6.6)`)에서는 말 몸체와 머리가 마당 울타리(`R`) 및 우측 가구 쪽으로 파고들고, `S398OnEast.png`(동향 출발 `(19.5, 3.5) → (23.4, 3.5)`)에서는 짐칸 뒷부분이 좌측 수직 난간(`R`, `X=18`)을 관통하며 말 앞부분이 마당 벤치·NPC 구역을 가로지름.
   - **권장 수정:** `EastRoadCart` 3·4구간 웨이포인트를 동쪽으로 약 1타일 여유를 두거나(또는 마당 입구 수직 난간 `R`과 정차 좌표를 소폭 조정), T-27 수레 외형 손질 시 말/끌채 전장을 약간 컴팩트하게 다듬으면 클리핑 해소 가능.

### 3.3 실캡처 육안 검수 — Round 9 T-27 기추적 항목 4건 확인
Opus가 `S398_REVIEW.md` 및 `TEAM-BOARD.md` T-27에 이미 올려 둔 4건 모두 캡처에서 그대로 확인됨:
1. **수레 머티리얼 과명도 (`S398FirstMile.png`, `S398Post.png`):** `east_road`의 따뜻한 저녁 저광원 아래에서 수레 나무(`0.45, 0.32, 0.18`)·말·후드가 밝은 베이지/회백 톤으로 떠 보임. 특히 `S398Post.png` 우상단에 보이는 마당의 어두운 목재 수레(`Board = 0.12, 0.085, 0.05`)와 한 화면에 대조되어 이질감이 큼. (참고: Grok의 `S399Cart/Standing.png`, `DriverTurned.png`는 기본 체커 머티리얼이었으나 S400 맵에서는 저장된 머티리얼 자체는 정상 로드됨.)
2. **말·마부 형태 (`S398Riding.png`, `S399Cart/Standing.png`):** 기본 큐브 조합이라 말과 마부가 직육면체 블록처럼 보임.
3. **탑승자 3인 일렬 겹침 (`S398Riding.png`, `S398Post.png`):** `SeatArrel / SeatElia / SeatTobias`가 모두 `X = -80`에 나란히 놓여 있어 탑다운 카메라 시선 축으로 세 명이 한 줄로 겹쳐 보임. 앞뒤·좌우로 살짝 엇갈리게 배치하면 실루엣 분리 개선됨.
4. **흉터 남자 외형 (`S398Post.png`, `S398Yard.png`):** 현재 일반 `traveler` 프리셋 그대로라 회색 코트와 흉터 구분이 없음.

---

## 4. Nit (비차단 소견)

1. **`ms_east_panel:2367` 영문 용어 미세 불일치:** 16장(26화)에서는 `"조정관"`을 `"one adjuster"`로 번역했으나, `ms_east_panel:2367`에서는 `"one coordinator"`로 표기함. (한국어 원문 `"조정관"`은 동일하므로 급하지 않음.)
2. **`S398Scar.png` 서술 중 직전 화자 초상화 유지:** `ms_east_yard:2410~2414`의 흉터 남자 묘사 서술 중 바로 앞 대사(`2409` 엘리아 `"말랐어. 바닥까지."`)의 초상화가 우측에 남아 있음. 기존 Memoria 서술행 동작과 동일하며, 흉터 남자에게 잘못된 초상화가 배정된 것은 아님을 확인.
3. **`ms_east_rest` 넷째 마일 쉼터 정차:** 원고 32화에서는 나무 밑에 앉아 빵을 나누지만, 필드에서는 탑승 상태로 `Dark` 씬을 재생하고 종료 후 2구간을 이어감. 어차피 `Dark` 배경 위 연출이고 하차·재탑승 동선을 과도하게 늘리지 않은 합리적 단순화로 판단.
