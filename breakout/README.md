# Breakout - OpenGL C++ 학습 프로젝트

OpenGL 3.3 Core Profile과 C++17로 만든 벽돌깨기 게임입니다.

## 빌드 방법

```bash
cd breakout
mkdir build && cd build
cmake ..
make -j4
./breakout
```

> GLFW, GLM은 CMake FetchContent로 자동 다운로드됩니다. (인터넷 연결 필요)

## 조작 방법

| 키 | 동작 |
|---|---|
| `←` / `A` | 패들 왼쪽 이동 |
| `→` / `D` | 패들 오른쪽 이동 |
| `Space` | 공 발사 |
| `R` | 재시작 |
| `ESC` | 종료 |

## 게임 규칙

- 생명 3개로 시작 (화면 하단 빨간 사각형)
- 공이 바닥에 떨어지면 생명 -1
- 모든 벽돌 파괴 시 승리
- 생명이 0이 되면 게임 오버

## 배우는 OpenGL 개념

| 파일 | 개념 |
|---|---|
| `shader.cpp` | 셰이더 컴파일, 링크, uniform 변수 |
| `sprite_renderer.cpp` | VAO/VBO, 정점 데이터, 렌더링 루프 |
| `game.cpp` | 직교 투영(ortho), 게임 루프 |
| `ball.cpp` | 원-AABB 충돌 감지 |
| `shaders/sprite.vert` | GLSL 버텍스 셰이더, 모델/투영 변환 |
| `shaders/sprite.frag` | GLSL 프래그먼트 셰이더, 색상 출력 |

## 프로젝트 구조

```
breakout/
├── CMakeLists.txt          # 빌드 설정 (FetchContent로 의존성 자동 관리)
├── src/
│   ├── main.cpp            # 진입점, GLFW 윈도우 생성, 게임 루프
│   ├── game.h/cpp          # 게임 전체 상태 관리
│   ├── shader.h/cpp        # GLSL 셰이더 로드/컴파일 래퍼
│   ├── sprite_renderer.h/cpp # 사각형 렌더링 (VAO/VBO)
│   ├── ball.h/cpp          # 공 물리, 충돌
│   ├── paddle.h/cpp        # 패들 이동
│   ├── brick.h             # 벽돌 데이터
│   └── game_level.h/cpp    # 레벨 레이아웃 생성
├── shaders/
│   ├── sprite.vert         # 버텍스 셰이더
│   └── sprite.frag         # 프래그먼트 셰이더
└── external/glad/          # OpenGL 함수 로더
```
