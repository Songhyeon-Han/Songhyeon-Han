#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#include <fcntl.h>

const int BOARD_WIDTH = 10;
const int BOARD_HEIGHT = 20;
const int TICK_MS = 500000;

const std::vector<std::vector<std::vector<int>>> TETROMINOES = {
    {{1,1,1,1}},
    {{1,1},{1,1}},
    {{0,1,0},{1,1,1}},
    {{1,0,0},{1,1,1}},
    {{0,0,1},{1,1,1}},
    {{1,1,0},{0,1,1}},
    {{0,1,1},{1,1,0}}
};

const std::string COLORS[] = {
    "\033[36m", "\033[33m", "\033[35m",
    "\033[34m", "\033[37m", "\033[32m", "\033[31m"
};
const std::string RESET = "\033[0m";
const std::string GRAY = "\033[90m";

struct Piece {
    std::vector<std::vector<int>> shape;
    int x, y, color;
};

int board[BOARD_HEIGHT][BOARD_WIDTH] = {};
int colors[BOARD_HEIGHT][BOARD_WIDTH] = {};
int score = 0;
int lines_cleared = 0;
int level = 1;
bool game_over = false;

struct termios orig_termios;

void disable_raw_mode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
    std::cout << "\033[?25h";
}

void enable_raw_mode() {
    tcgetattr(STDIN_FILENO, &orig_termios);
    atexit(disable_raw_mode);
    struct termios raw = orig_termios;
    raw.c_lflag &= ~(ECHO | ICANON);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    std::cout << "\033[?25l";
}

bool key_pressed() {
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    struct timeval tv = {0, 0};
    return select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &tv) > 0;
}

int read_key() {
    char c;
    if (read(STDIN_FILENO, &c, 1) != 1) return -1;
    if (c == 27) {
        char seq[2];
        if (read(STDIN_FILENO, &seq[0], 1) != 1) return 27;
        if (read(STDIN_FILENO, &seq[1], 1) != 1) return 27;
        if (seq[0] == '[') {
            switch (seq[1]) {
                case 'A': return 1000; // up
                case 'B': return 1001; // down
                case 'C': return 1002; // right
                case 'D': return 1003; // left
            }
        }
        return 27;
    }
    return c;
}

Piece new_piece() {
    int idx = rand() % TETROMINOES.size();
    Piece p;
    p.shape = TETROMINOES[idx];
    p.color = idx;
    p.x = BOARD_WIDTH / 2 - (int)p.shape[0].size() / 2;
    p.y = 0;
    return p;
}

bool collides(const Piece& p, int dx, int dy) {
    for (int r = 0; r < (int)p.shape.size(); r++) {
        for (int c = 0; c < (int)p.shape[r].size(); c++) {
            if (!p.shape[r][c]) continue;
            int nx = p.x + c + dx;
            int ny = p.y + r + dy;
            if (nx < 0 || nx >= BOARD_WIDTH || ny >= BOARD_HEIGHT) return true;
            if (ny >= 0 && board[ny][nx]) return true;
        }
    }
    return false;
}

Piece rotate(const Piece& p) {
    Piece rotated = p;
    int rows = p.shape.size(), cols = p.shape[0].size();
    rotated.shape.assign(cols, std::vector<int>(rows));
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
            rotated.shape[c][rows - 1 - r] = p.shape[r][c];
    return rotated;
}

void lock_piece(const Piece& p) {
    for (int r = 0; r < (int)p.shape.size(); r++)
        for (int c = 0; c < (int)p.shape[r].size(); c++)
            if (p.shape[r][c] && p.y + r >= 0)
                board[p.y + r][p.x + c] = 1,
                colors[p.y + r][p.x + c] = p.color;
}

int clear_lines() {
    int cleared = 0;
    for (int r = BOARD_HEIGHT - 1; r >= 0; r--) {
        bool full = true;
        for (int c = 0; c < BOARD_WIDTH; c++)
            if (!board[r][c]) { full = false; break; }
        if (full) {
            cleared++;
            for (int rr = r; rr > 0; rr--)
                for (int c = 0; c < BOARD_WIDTH; c++) {
                    board[rr][c] = board[rr - 1][c];
                    colors[rr][c] = colors[rr - 1][c];
                }
            for (int c = 0; c < BOARD_WIDTH; c++)
                board[0][c] = 0;
            r++;
        }
    }
    return cleared;
}

int ghost_y(const Piece& p) {
    int dy = 0;
    while (!collides(p, 0, dy + 1)) dy++;
    return p.y + dy;
}

void render(const Piece& current, const Piece& next) {
    std::cout << "\033[H";

    int gy = ghost_y(current);

    std::string buf;
    buf += "  ╔";
    for (int i = 0; i < BOARD_WIDTH * 2; i++) buf += "═";
    buf += "╗\n";

    for (int r = 0; r < BOARD_HEIGHT; r++) {
        char row_label[4];
        snprintf(row_label, sizeof(row_label), "%2d", r);
        buf += row_label;
        buf += "║";
        for (int c = 0; c < BOARD_WIDTH; c++) {
            bool is_current = false;
            bool is_ghost = false;
            int piece_color = 0;

            for (int pr = 0; pr < (int)current.shape.size(); pr++)
                for (int pc = 0; pc < (int)current.shape[pr].size(); pc++)
                    if (current.shape[pr][pc]) {
                        if (current.y + pr == r && current.x + pc == c)
                            is_current = true, piece_color = current.color;
                        if (gy + pr == r && current.x + pc == c)
                            is_ghost = true;
                    }

            if (is_current) {
                buf += COLORS[piece_color] + "██" + RESET;
            } else if (board[r][c]) {
                buf += COLORS[colors[r][c]] + "██" + RESET;
            } else if (is_ghost) {
                buf += GRAY + "░░" + RESET;
            } else {
                buf += "  ";
            }
        }
        buf += "║";

        if (r == 0) buf += "  NEXT:";
        if (r >= 1 && r <= 4) {
            buf += "  ";
            int nr = r - 1;
            if (nr < (int)next.shape.size()) {
                for (int nc = 0; nc < (int)next.shape[nr].size(); nc++) {
                    if (next.shape[nr][nc])
                        buf += COLORS[next.color] + "██" + RESET;
                    else
                        buf += "  ";
                }
            }
        }
        if (r == 6)  buf += "  SCORE: " + std::to_string(score);
        if (r == 7)  buf += "  LINES: " + std::to_string(lines_cleared);
        if (r == 8)  buf += "  LEVEL: " + std::to_string(level);
        if (r == 10) buf += "  ← → : Move";
        if (r == 11) buf += "  ↑   : Rotate";
        if (r == 12) buf += "  ↓   : Soft drop";
        if (r == 13) buf += "  SPC : Hard drop";
        if (r == 14) buf += "  q   : Quit";

        buf += "\n";
    }

    buf += "  ╚";
    for (int i = 0; i < BOARD_WIDTH * 2; i++) buf += "═";
    buf += "╝\n";

    std::cout << buf << std::flush;
}

int main() {
    srand(time(nullptr));
    enable_raw_mode();
    std::cout << "\033[2J";

    Piece current = new_piece();
    Piece next = new_piece();
    int tick_count = 0;
    int drop_interval = 10;

    while (!game_over) {
        render(current, next);
        usleep(50000);
        tick_count++;

        while (key_pressed()) {
            int key = read_key();
            if (key == 'q' || key == 'Q') { game_over = true; break; }
            if (key == 1003 && !collides(current, -1, 0)) current.x--;
            if (key == 1002 && !collides(current, 1, 0))  current.x++;
            if (key == 1001 && !collides(current, 0, 1))  current.y++;
            if (key == 1000) {
                Piece r = rotate(current);
                if (!collides(r, 0, 0)) current = r;
                else if (!collides(r, -1, 0)) { r.x--; current = r; }
                else if (!collides(r, 1, 0))  { r.x++; current = r; }
            }
            if (key == ' ') {
                while (!collides(current, 0, 1)) current.y++;
                tick_count = drop_interval;
            }
        }

        if (tick_count >= drop_interval) {
            tick_count = 0;
            if (!collides(current, 0, 1)) {
                current.y++;
            } else {
                lock_piece(current);
                int cl = clear_lines();
                if (cl > 0) {
                    int pts[] = {0, 100, 300, 500, 800};
                    score += pts[cl] * level;
                    lines_cleared += cl;
                    level = lines_cleared / 10 + 1;
                    drop_interval = std::max(2, 10 - (level - 1));
                }
                current = next;
                next = new_piece();
                if (collides(current, 0, 0)) game_over = true;
            }
        }
    }

    disable_raw_mode();
    std::cout << "\033[2J\033[H";
    std::cout << "\n  ╔══════════════════════╗\n";
    std::cout << "  ║     GAME OVER!       ║\n";
    std::cout << "  ║  Score: " << score << std::string(14 - std::to_string(score).size(), ' ') << "║\n";
    std::cout << "  ║  Lines: " << lines_cleared << std::string(14 - std::to_string(lines_cleared).size(), ' ') << "║\n";
    std::cout << "  ║  Level: " << level << std::string(14 - std::to_string(level).size(), ' ') << "║\n";
    std::cout << "  ╚══════════════════════╝\n\n";

    return 0;
}
