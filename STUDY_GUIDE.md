# D3D11Mini — 내 학습 노트

## 한 줄로

**Unity 없이 Win32 + D3D11로 돌아가는 2D 플랫포머 미니 게임** — 프레임 루프·스프라이트 그리기·Present를 직접 짜 본 보조 학습.

---

## 실행 · 조작

- VS2022 **Debug | x64** → F5  
- `A` / `D` 이동, `Space` 점프  
- 배경 + 타일맵 + 캐릭터 (에셋 없으면 체커보드)

자세한 소개: **`README.md`**

---

## 한 프레임 따라가기

```
F5
  → Gfx_Init (Device, SwapChain, Sprite, Tilemap, 배경)
  → loop:
       Update → Tilemap_UpdatePlayer
       Gfx_Render:
         Clear → 배경 → 타일들 → 플레이어 → Present
```

**볼 파일:** `D3D11Mini.cpp` → `Tilemap.cpp` → `Gfx.cpp` → `Sprite.cpp`

**맵 편집:** `Tilemap.cpp`의 `gMap[][]` — `0` 빈칸, `1` 벽

---

## 면접·헷갈림 한눈에

| Unity | D3D11Mini |
|:--|:--|
| Play 루프 | `while` + `PeekMessage` + `Update` + `Gfx_Render` |
| SpriteRenderer | `DrawIndexed` + texture + shader |
| Tilemap | `gMap` 배열 + `Tilemap_Draw` |
| 화면 출력 | `Present` |

**한 줄:** Unity가 대신 하던 **그리기·프레젠트**를 `Gfx.cpp` / `Sprite.cpp`에서 직접 호출.

---

## 메모

- 
