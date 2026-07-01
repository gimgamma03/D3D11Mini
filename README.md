# D3D11Mini

Unity 없이 **Win32 + Direct3D 11**로 만든 **2D 플랫포머 미니 게임**입니다.

메인 포트폴리오(Project FD, SnakeDefender)의 **보조 학습 프로젝트**로, “Unity가 Play 때 내부에서 하는 **프레임 루프·스프라이트 그리기·화면 출력**”을 직접 코드로 확인하기 위한 목적입니다. 완성형 DirectX 게임 엔진이 아닙니다.

---

## 실행하면 보이는 것

- 나무 배경 + 타일맵(바닥·발판) + 캐릭터 스프라이트
- **간이 2D 플랫포머**: 좌우 이동, 점프, 중력, 타일 충돌
- 스테이지 클리어·적·UI 없음 — **한 화면에서 돌아가는 데모** 수준

| 조작 | 동작 |
|:--|:--|
| `A` / `D` | 좌우 이동 |
| `Space` | 점프 (바닥에 닿았을 때만) |

---

## 빌드 · 실행

**요구:** Visual Studio 2022, Windows SDK, **C++ 데스크톱**, **x64**

1. `D3D11Mini.sln` 열기  
2. 구성: **Debug \| x64** (Release도 동일)  
3. **F5**

빌드 시 `assets\Sprites` 폴더가 exe 옆으로 자동 복사됩니다.  
Kenney PNG가 없으면 `TextureLoader`가 **체커보드** 텍스처로 대체합니다.

---

## 프로젝트가 어떻게 돌아가나

### 한 프레임 흐름

```
wWinMain 루프
  PeekMessage          ← 창 메시지(닫기, 리사이즈)
  Update(deltaTime)    ← 입력, 중력, 타일 충돌 (CPU)
  Gfx_Render()
    Clear
    배경 Draw
    타일맵 Draw (타일마다 DrawIndexed)
    플레이어 Draw (DrawIndexed 1회)
    Present            ← back buffer → 모니터
```

Unity로 비유하면: **Update** → Camera가 **Clear + 스프라이트 Draw** → **화면 flip(Present)** 과 같은 축입니다.

### 코드 역할 (파일 지도)

| 파일 | 역할 |
|:--|:--|
| `D3D11Mini.cpp` | 프로그램 입구, 게임 루프, `Update` / `Render` |
| `Gfx.cpp` | D3D11 장치·스왑체인, `Clear` / `Present`, 그리기 순서 조율 |
| `Sprite.cpp` | HLSL 컴파일, 버퍼, 플레이어·타일·배경 드로우 |
| `Tilemap.cpp` | `gMap[][]` 타일맵, 점프·중력·AABB 충돌 |
| `TextureLoader.cpp` | PNG(WIC) → GPU 텍스처, 없으면 체커보드 생성 |
| `shaders/Sprite.hlsl` | GPU 정점·픽셀 셰이더 |

### 타일맵 편집

좌표를 코드에 하나하나 넣지 않습니다. `Tilemap.cpp`의 **`gMap` 2차원 배열**만 수정합니다.

- `0` = 빈 칸  
- `1` = 벽(타일 그림 + 충돌)

### 에셋 (exe 옆 경로)

| 용도 | 경로 |
|:--|:--|
| 플레이어 | `assets\Sprites\Characters\Default\character_beige_idle.png` |
| 타일 | `assets\Sprites\Tiles\Default\terrain_dirt_block.png` |
| 배경 | `assets\Sprites\Backgrounds\Default\background_color_trees.png` |

소스는 프로젝트 루트 `assets\Sprites\` 에 두면 빌드 시 복사됩니다.

---

## Unity와의 관계

| Unity | D3D11Mini |
|:--|:--|
| Play 루프 | `wWinMain` + `PeekMessage` + 매 프레임 `Update` / `Gfx_Render` |
| SpriteRenderer | 쿼드 메시 + 텍스처 + 셰이더 + `DrawIndexed` |
| Tilemap | `int gMap[][]` 배열 + 타일마다 드로우 |
| Import PNG | `TextureLoader` → GPU 업로드 |
| 화면 출력 | `SwapChain->Present` |

**DirectX를 하는 이유:** Unity 대체가 아니라, 엔진이 맡는 **그리기·프레젠트**를 한 번 직접 짜 보며 Snake Profiler에서 본 병목과 **같은 말로** 설명하고 싶어서입니다.

---

## 하지 않은 것 (의도적 범위)

- D3D12, 물리 엔진, 카메라 스크롤, 스프라이트 애니메이션 시트  
- Entity vector, 씬 전환, 멀티 스테이지  

---

## 더 읽을 문서

- `STUDY_GUIDE.md` — 프레임 따라가기 요약  
- MyPortfolio `D3D11 설명.md` — 학습 노트, 포폴 bullet, 면접용 정리  
