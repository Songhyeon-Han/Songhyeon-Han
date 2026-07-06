// ============================================================
// C++ 콘솔 테트리스 - 단계별 학습용
// ============================================================
// 이 프로그램은 크게 6개 파트로 나뉩니다:
//   1. 데이터 정의 (블록 모양, 색상, 게임판)
//   2. 터미널 제어 (키 입력을 실시간으로 받기)
//   3. 게임 로직 (충돌 판정, 회전, 줄 삭제)
//   4. 렌더링 (화면에 게임판 그리기)
//   5. 메인 루프 (모든 것을 조합해서 게임 실행)
//   6. 게임 오버 처리
// ============================================================

// --- 헤더 파일 ---
#include <iostream>   // cout으로 화면 출력
#include <vector>     // 가변 크기 배열 (블록 모양 저장용)
#include <cstdlib>    // rand(), srand() - 랜덤 블록 생성
#include <ctime>      // time() - 랜덤 시드
#include <termios.h>  // 터미널 설정 (raw mode로 즉시 키 입력 받기)
#include <unistd.h>   // read(), usleep() - 키 읽기, 시간 지연
#include <sys/select.h> // select() - 키가 눌렸는지 확인
#include <fcntl.h>    // 파일 제어

// ============================================================
// [파트 1] 데이터 정의 - 게임의 기본 설정값들
// ============================================================

// 게임판 크기 (표준 테트리스: 가로 10, 세로 20)
const int BOARD_WIDTH = 10;
const int BOARD_HEIGHT = 20;
const int TICK_MS = 500000; // 0.5초 (마이크로초 단위)

// 7가지 테트로미노(블록) 모양 정의
// 각 블록은 2차원 배열로, 1이 있는 곳이 블록이 채워진 칸
//
// [0] I블록: ████████    [1] O블록: ████
//                                  ████
//
// [2] T블록:   ██        [3] L블록: ██
//            ██████               ██████
//
// [4] J블록:     ██      [5] S블록: ████
//            ██████                 ████
//
// [6] Z블록: ████
//              ████
const std::vector<std::vector<std::vector<int>>> TETROMINOES = {
    {{1,1,1,1}},           // I - 가로 일자
    {{1,1},{1,1}},         // O - 정사각형
    {{0,1,0},{1,1,1}},     // T - T자 모양
    {{1,0,0},{1,1,1}},     // L - L자 모양
    {{0,0,1},{1,1,1}},     // J - J자 모양 (L 반대)
    {{1,1,0},{0,1,1}},     // S - S자 모양
    {{0,1,1},{1,1,0}}      // Z - Z자 모양 (S 반대)
};

// ANSI 이스케이프 코드로 터미널 색상 지정
// "\033[" 은 이스케이프 시퀀스의 시작
// 각 숫자는 색상 코드: 36=시안, 33=노랑, 35=마젠타 등
const std::string COLORS[] = {
    "\033[36m",  // I - 시안 (하늘색)
    "\033[33m",  // O - 노란색
    "\033[35m",  // T - 마젠타 (보라)
    "\033[34m",  // L - 파란색
    "\033[37m",  // J - 흰색
    "\033[32m",  // S - 초록색
    "\033[31m"   // Z - 빨간색
};
const std::string RESET = "\033[0m";   // 색상 초기화
const std::string GRAY = "\033[90m";   // 회색 (고스트 피스용)

// 현재 움직이는 블록을 표현하는 구조체
struct Piece {
    std::vector<std::vector<int>> shape; // 블록의 모양 (2D 배열)
    int x, y;    // 게임판에서의 위치 (왼쪽 위 기준)
    int color;   // 색상 인덱스 (COLORS 배열의 인덱스)
};

// ============================================================
// [파트 2] 게임 상태 - 전역 변수들
// ============================================================

// board[행][열] = 0이면 빈칸, 1이면 이미 쌓인 블록
int board[BOARD_HEIGHT][BOARD_WIDTH] = {};
// colors[행][열] = 해당 칸에 쌓인 블록의 색상 인덱스
int colors[BOARD_HEIGHT][BOARD_WIDTH] = {};
int score = 0;          // 현재 점수
int lines_cleared = 0;  // 총 삭제한 줄 수
int level = 1;          // 현재 레벨 (줄 10개당 1레벨 상승)
bool game_over = false; // 게임 종료 여부

// ============================================================
// [파트 3] 터미널 제어 - 키 입력을 실시간으로 받기
// ============================================================
// 일반적으로 터미널은 Enter를 눌러야 입력이 전달됩니다.
// 게임에서는 방향키를 누르자마자 반응해야 하므로
// "raw mode"로 전환하여 한 글자씩 즉시 받습니다.

struct termios orig_termios; // 원래 터미널 설정 백업

// raw mode 해제 - 프로그램 종료 시 원래 터미널 상태로 복원
void disable_raw_mode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
    std::cout << "\033[?25h"; // 커서 다시 보이게
}

// raw mode 활성화 - 키 입력을 즉시 받을 수 있게 설정
void enable_raw_mode() {
    tcgetattr(STDIN_FILENO, &orig_termios);  // 현재 설정 백업
    atexit(disable_raw_mode);  // 프로그램 종료 시 자동 복원

    struct termios raw = orig_termios;
    // ECHO 끄기: 입력한 키가 화면에 표시되지 않음
    // ICANON 끄기: Enter 없이 한 글자씩 바로 입력 받음
    raw.c_lflag &= ~(ECHO | ICANON);
    raw.c_cc[VMIN] = 0;   // read()가 최소 0바이트로도 리턴
    raw.c_cc[VTIME] = 0;  // read() 대기 시간 없음 (즉시 리턴)
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    std::cout << "\033[?25l"; // 커서 숨기기 (깜빡임 방지)
}

// 키가 눌려있는지 확인 (블로킹 없이)
// select()를 사용하여 stdin에 읽을 데이터가 있는지 체크
bool key_pressed() {
    fd_set fds;
    FD_ZERO(&fds);                    // fd_set 초기화
    FD_SET(STDIN_FILENO, &fds);       // stdin 감시 대상 등록
    struct timeval tv = {0, 0};       // 대기 시간 0 (즉시 리턴)
    return select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &tv) > 0;
}

// 키 읽기 - 방향키는 3바이트 시퀀스 (ESC [ A/B/C/D)
// 일반 키는 1바이트, 방향키는 "\033[A" 같은 3바이트로 전달됨
int read_key() {
    char c;
    if (read(STDIN_FILENO, &c, 1) != 1) return -1;

    // ESC(27)로 시작하면 방향키일 수 있음
    if (c == 27) {
        char seq[2];
        if (read(STDIN_FILENO, &seq[0], 1) != 1) return 27;
        if (read(STDIN_FILENO, &seq[1], 1) != 1) return 27;
        if (seq[0] == '[') {
            switch (seq[1]) {
                case 'A': return 1000; // 위 방향키
                case 'B': return 1001; // 아래 방향키
                case 'C': return 1002; // 오른쪽 방향키
                case 'D': return 1003; // 왼쪽 방향키
            }
        }
        return 27; // 그냥 ESC 키
    }
    return c; // 일반 문자 키 ('q', ' ' 등)
}

// ============================================================
// [파트 4] 게임 로직 - 테트리스의 핵심 규칙들
// ============================================================

// 새 블록 생성 - 7개 중 랜덤으로 하나 선택
Piece new_piece() {
    int idx = rand() % TETROMINOES.size(); // 0~6 중 랜덤
    Piece p;
    p.shape = TETROMINOES[idx];
    p.color = idx;
    // 게임판 가운데 위쪽에서 시작
    p.x = BOARD_WIDTH / 2 - (int)p.shape[0].size() / 2;
    p.y = 0;
    return p;
}

// 충돌 판정 - 블록이 (dx, dy)만큼 이동했을 때 충돌하는지 확인
// 벽, 바닥, 이미 쌓인 블록과 겹치면 true 반환
bool collides(const Piece& p, int dx, int dy) {
    // 블록의 모든 칸을 순회
    for (int r = 0; r < (int)p.shape.size(); r++) {
        for (int c = 0; c < (int)p.shape[r].size(); c++) {
            if (!p.shape[r][c]) continue; // 빈 칸은 건너뜀

            // 이동 후 좌표 계산
            int nx = p.x + c + dx;  // 새 x 위치
            int ny = p.y + r + dy;  // 새 y 위치

            // 범위 체크: 왼쪽 벽, 오른쪽 벽, 바닥
            if (nx < 0 || nx >= BOARD_WIDTH || ny >= BOARD_HEIGHT)
                return true;

            // 이미 쌓인 블록과 겹치는지 확인
            if (ny >= 0 && board[ny][nx])
                return true;
        }
    }
    return false; // 충돌 없음
}

// 블록 회전 - 시계 방향 90도 회전
// 행렬 전치 후 좌우 반전하는 원리
// 원래[r][c] -> 새로운[c][rows-1-r]
Piece rotate(const Piece& p) {
    Piece rotated = p;
    int rows = p.shape.size();
    int cols = p.shape[0].size();
    // 회전 후 크기: rows x cols -> cols x rows
    rotated.shape.assign(cols, std::vector<int>(rows));
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
            rotated.shape[c][rows - 1 - r] = p.shape[r][c];
    return rotated;
}

// 블록 고정 - 현재 블록을 게임판에 영구적으로 배치
void lock_piece(const Piece& p) {
    for (int r = 0; r < (int)p.shape.size(); r++)
        for (int c = 0; c < (int)p.shape[r].size(); c++)
            if (p.shape[r][c] && p.y + r >= 0) {
                board[p.y + r][p.x + c] = 1;          // 칸 채우기
                colors[p.y + r][p.x + c] = p.color;   // 색상 기록
            }
}

// 줄 삭제 - 가득 찬 줄을 찾아서 삭제하고 위의 줄을 내림
int clear_lines() {
    int cleared = 0;
    // 아래에서 위로 검사 (삭제 후 윗줄이 내려오므로)
    for (int r = BOARD_HEIGHT - 1; r >= 0; r--) {
        // 이 줄이 꽉 찼는지 확인
        bool full = true;
        for (int c = 0; c < BOARD_WIDTH; c++)
            if (!board[r][c]) { full = false; break; }

        if (full) {
            cleared++;
            // 이 줄 위의 모든 줄을 한 칸씩 아래로 복사
            for (int rr = r; rr > 0; rr--)
                for (int c = 0; c < BOARD_WIDTH; c++) {
                    board[rr][c] = board[rr - 1][c];
                    colors[rr][c] = colors[rr - 1][c];
                }
            // 맨 윗줄 비우기
            for (int c = 0; c < BOARD_WIDTH; c++)
                board[0][c] = 0;
            // 줄이 내려왔으므로 같은 행을 다시 검사
            r++;
        }
    }
    return cleared;
}

// 고스트 피스 - 블록이 떨어질 최종 위치의 y좌표 계산
// 현재 위치에서 충돌할 때까지 아래로 이동시켜봄
int ghost_y(const Piece& p) {
    int dy = 0;
    while (!collides(p, 0, dy + 1)) dy++;
    return p.y + dy;
}

// ============================================================
// [파트 5] 렌더링 - 게임 화면 그리기
// ============================================================

// 매 프레임마다 전체 화면을 다시 그림
// ANSI 이스케이프 코드로 커서를 (0,0)으로 이동 후 덮어쓰기
void render(const Piece& current, const Piece& next) {
    // "\033[H" = 커서를 화면 왼쪽 위로 이동 (깜빡임 없이 덮어쓰기)
    std::cout << "\033[H";

    int gy = ghost_y(current); // 고스트 피스 y위치

    // 문자열 버퍼에 한 번에 모아서 출력 (깜빡임 방지)
    std::string buf;

    // 상단 테두리
    buf += "  \xe2\x95\x94"; // ╔
    for (int i = 0; i < BOARD_WIDTH * 2; i++) buf += "\xe2\x95\x90"; // ═
    buf += "\xe2\x95\x97\n"; // ╗

    // 게임판 본체 (20줄)
    for (int r = 0; r < BOARD_HEIGHT; r++) {
        // 왼쪽에 행 번호 표시
        char row_label[4];
        snprintf(row_label, sizeof(row_label), "%2d", r);
        buf += row_label;
        buf += "\xe2\x95\x91"; // ║ 왼쪽 벽

        // 각 칸 그리기
        for (int c = 0; c < BOARD_WIDTH; c++) {
            bool is_current = false; // 현재 움직이는 블록인가?
            bool is_ghost = false;   // 고스트 피스인가?
            int piece_color = 0;

            // 현재 블록의 각 칸이 이 위치에 해당하는지 확인
            for (int pr = 0; pr < (int)current.shape.size(); pr++)
                for (int pc = 0; pc < (int)current.shape[pr].size(); pc++)
                    if (current.shape[pr][pc]) {
                        if (current.y + pr == r && current.x + pc == c)
                            is_current = true, piece_color = current.color;
                        if (gy + pr == r && current.x + pc == c)
                            is_ghost = true;
                    }

            // 우선순위: 현재블록 > 쌓인블록 > 고스트 > 빈칸
            if (is_current) {
                buf += COLORS[piece_color] + "\xe2\x96\x88\xe2\x96\x88" + RESET; // ██ (채워진 블록)
            } else if (board[r][c]) {
                buf += COLORS[colors[r][c]] + "\xe2\x96\x88\xe2\x96\x88" + RESET;
            } else if (is_ghost) {
                buf += GRAY + "\xe2\x96\x91\xe2\x96\x91" + RESET; // ░░ (반투명 미리보기)
            } else {
                buf += "  "; // 빈 칸
            }
        }
        buf += "\xe2\x95\x91"; // ║ 오른쪽 벽

        // 오른쪽 패널: 다음 블록, 점수, 조작법 표시
        if (r == 0) buf += "  NEXT:";
        if (r >= 1 && r <= 4) {
            buf += "  ";
            int nr = r - 1;
            if (nr < (int)next.shape.size()) {
                for (int nc = 0; nc < (int)next.shape[nr].size(); nc++) {
                    if (next.shape[nr][nc])
                        buf += COLORS[next.color] + "\xe2\x96\x88\xe2\x96\x88" + RESET;
                    else
                        buf += "  ";
                }
            }
        }
        if (r == 6)  buf += "  SCORE: " + std::to_string(score);
        if (r == 7)  buf += "  LINES: " + std::to_string(lines_cleared);
        if (r == 8)  buf += "  LEVEL: " + std::to_string(level);
        if (r == 10) buf += "  \xe2\x86\x90 \xe2\x86\x92 : Move";
        if (r == 11) buf += "  \xe2\x86\x91   : Rotate";
        if (r == 12) buf += "  \xe2\x86\x93   : Soft drop";
        if (r == 13) buf += "  SPC : Hard drop";
        if (r == 14) buf += "  q   : Quit";

        buf += "\n";
    }

    // 하단 테두리
    buf += "  \xe2\x95\x9a"; // ╚
    for (int i = 0; i < BOARD_WIDTH * 2; i++) buf += "\xe2\x95\x90"; // ═
    buf += "\xe2\x95\x9d\n"; // ╝

    // 버퍼를 한 번에 출력 (깜빡임 최소화)
    std::cout << buf << std::flush;
}

// ============================================================
// [파트 6] 메인 루프 - 게임 실행의 흐름
// ============================================================
//
// 게임 루프의 기본 구조:
//   1. 화면 그리기 (render)
//   2. 짧은 대기 (50ms = 0.05초, 약 20fps)
//   3. 키 입력 처리 (이동, 회전, 드롭)
//   4. 일정 간격마다 블록 자동 낙하
//   5. 바닥에 닿으면 고정 -> 줄 삭제 -> 새 블록
//   6. 새 블록이 놓일 자리가 없으면 게임 오버

int main() {
    srand(time(nullptr));    // 랜덤 시드 초기화 (매번 다른 블록 순서)
    enable_raw_mode();       // 터미널을 raw mode로 전환
    std::cout << "\033[2J";  // 화면 전체 지우기

    Piece current = new_piece();  // 현재 조작 중인 블록
    Piece next = new_piece();     // 다음에 나올 블록 (미리보기)
    int tick_count = 0;           // 프레임 카운터
    int drop_interval = 10;       // 몇 프레임마다 자동 낙하 (10 = 0.5초)

    // === 메인 게임 루프 ===
    while (!game_over) {
        // [1] 현재 상태를 화면에 그리기
        render(current, next);

        // [2] 50ms 대기 (프레임 속도 제어)
        usleep(50000);
        tick_count++;

        // [3] 키 입력 처리 - 눌린 키가 있으면 모두 처리
        while (key_pressed()) {
            int key = read_key();

            // q키: 게임 종료
            if (key == 'q' || key == 'Q') { game_over = true; break; }

            // 왼쪽 방향키: 충돌하지 않으면 왼쪽 이동
            if (key == 1003 && !collides(current, -1, 0)) current.x--;

            // 오른쪽 방향키: 충돌하지 않으면 오른쪽 이동
            if (key == 1002 && !collides(current, 1, 0))  current.x++;

            // 아래 방향키: 충돌하지 않으면 한 칸 아래 (소프트 드롭)
            if (key == 1001 && !collides(current, 0, 1))  current.y++;

            // 위 방향키: 회전 (벽에 걸리면 좌우로 밀어서 시도 = 벽 차기)
            if (key == 1000) {
                Piece r = rotate(current);
                if (!collides(r, 0, 0))       current = r;       // 그냥 회전
                else if (!collides(r, -1, 0)) { r.x--; current = r; } // 왼쪽으로 밀기
                else if (!collides(r, 1, 0))  { r.x++; current = r; } // 오른쪽으로 밀기
            }

            // 스페이스: 하드 드롭 (바닥까지 즉시 떨어뜨리기)
            if (key == ' ') {
                while (!collides(current, 0, 1)) current.y++;
                tick_count = drop_interval; // 즉시 고정되도록
            }
        }

        // [4] 자동 낙하 - drop_interval 프레임마다 한 칸씩 떨어짐
        if (tick_count >= drop_interval) {
            tick_count = 0;

            if (!collides(current, 0, 1)) {
                // 아래로 이동 가능하면 한 칸 내려감
                current.y++;
            } else {
                // [5] 바닥에 닿으면 블록 고정
                lock_piece(current);

                // 줄 삭제 확인 및 점수 계산
                int cl = clear_lines();
                if (cl > 0) {
                    // 동시에 지운 줄 수에 따라 점수 차등 (1줄=100, 2줄=300, 3줄=500, 4줄=800)
                    int pts[] = {0, 100, 300, 500, 800};
                    score += pts[cl] * level;   // 레벨 배수 적용
                    lines_cleared += cl;
                    level = lines_cleared / 10 + 1;  // 10줄마다 레벨업
                    // 레벨이 오를수록 낙하 간격 감소 (최소 2)
                    drop_interval = std::max(2, 10 - (level - 1));
                }

                // 다음 블록으로 교체
                current = next;
                next = new_piece();

                // [6] 새 블록이 시작 위치에서 이미 충돌하면 게임 오버
                if (collides(current, 0, 0)) game_over = true;
            }
        }
    }

    // === 게임 종료 처리 ===
    disable_raw_mode();           // 터미널 원래 상태로 복원
    std::cout << "\033[2J\033[H"; // 화면 지우기

    // 최종 점수 표시
    std::cout << "\n  \xe2\x95\x94\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x97\n";
    std::cout << "  \xe2\x95\x91     GAME OVER!       \xe2\x95\x91\n";
    std::cout << "  \xe2\x95\x91  Score: " << score << std::string(14 - std::to_string(score).size(), ' ') << "\xe2\x95\x91\n";
    std::cout << "  \xe2\x95\x91  Lines: " << lines_cleared << std::string(14 - std::to_string(lines_cleared).size(), ' ') << "\xe2\x95\x91\n";
    std::cout << "  \xe2\x95\x91  Level: " << level << std::string(14 - std::to_string(level).size(), ' ') << "\xe2\x95\x91\n";
    std::cout << "  \xe2\x95\x9a\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x9d\n\n";

    return 0;
}
