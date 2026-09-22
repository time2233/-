/*
 * Windows console Tetris
 * Build (MinGW): gcc -std=c11 -O2 tetris.c -o tetris.exe
 */
#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>

#define WIDTH 10
#define HEIGHT 20
#define FRAME_MS 35

enum { EMPTY, CYAN, BLUE, ORANGE, YELLOW, GREEN, PURPLE, RED };

typedef struct {
    int x, y, type, rotation;
} Piece;

static const unsigned short SHAPES[7][4] = {
    {0x0F00, 0x2222, 0x00F0, 0x4444}, /* I */
    {0x8E00, 0x6440, 0x0E20, 0x44C0}, /* J */
    {0x2E00, 0x4460, 0x0E80, 0xC440}, /* L */
    {0x6600, 0x6600, 0x6600, 0x6600}, /* O */
    {0x6C00, 0x4620, 0x6C00, 0x4620}, /* S */
    {0x4E00, 0x4640, 0x0E40, 0x4C40}, /* T */
    {0xC600, 0x2640, 0xC600, 0x2640}  /* Z */
};

static int board[HEIGHT][WIDTH];
static HANDLE console;

static int cell_at(int type, int rotation, int row, int col) {
    return (SHAPES[type][rotation & 3] & (0x8000 >> (row * 4 + col))) != 0;
}

static int collides(Piece p) {
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            int bx, by;
            if (!cell_at(p.type, p.rotation, row, col)) continue;
            bx = p.x + col;
            by = p.y + row;
            if (bx < 0 || bx >= WIDTH || by >= HEIGHT) return 1;
            if (by >= 0 && board[by][bx] != EMPTY) return 1;
        }
    }
    return 0;
}

static void lock_piece(Piece p) {
    for (int row = 0; row < 4; ++row)
        for (int col = 0; col < 4; ++col)
            if (cell_at(p.type, p.rotation, row, col) && p.y + row >= 0)
                board[p.y + row][p.x + col] = p.type + 1;
}

static int clear_lines(void) {
    int lines = 0;
    for (int row = HEIGHT - 1; row >= 0; --row) {
        int full = 1;
        for (int col = 0; col < WIDTH; ++col)
            if (board[row][col] == EMPTY) full = 0;
        if (full) {
            for (int y = row; y > 0; --y)
                for (int x = 0; x < WIDTH; ++x)
                    board[y][x] = board[y - 1][x];
            for (int x = 0; x < WIDTH; ++x) board[0][x] = EMPTY;
            ++lines;
            ++row;
        }
    }
    return lines;
}

static WORD color_for(int value) {
    static const WORD colors[] = {
        0, FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY,
        FOREGROUND_BLUE | FOREGROUND_INTENSITY,
        FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY,
        FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY,
        FOREGROUND_GREEN | FOREGROUND_INTENSITY,
        FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY,
        FOREGROUND_RED | FOREGROUND_INTENSITY
    };
    return colors[value];
}

static int piece_cell(Piece p, int x, int y) {
    int row = y - p.y, col = x - p.x;
    return row >= 0 && row < 4 && col >= 0 && col < 4 &&
           cell_at(p.type, p.rotation, row, col);
}

static void put_colored(const char *text, int value) {
    SetConsoleTextAttribute(console, color_for(value));
    fputs(text, stdout);
    SetConsoleTextAttribute(console, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

static void draw(Piece current, int next, int score, int lines, int level) {
    COORD home = {0, 0};
    SetConsoleCursorPosition(console, home);
    printf("C TETRIS  |  A/D: MOVE  W: ROTATE  S: SOFT DROP  SPACE: HARD DROP  P: PAUSE  Q: QUIT\n");
    printf("+--------------------+     SCORE: %-7d\n", score);
    for (int y = 0; y < HEIGHT; ++y) {
        printf("|");
        for (int x = 0; x < WIDTH; ++x) {
            int value = piece_cell(current, x, y) ? current.type + 1 : board[y][x];
            if (value) put_colored("[]", value); else fputs("  ", stdout);
        }
        if (y == 1) printf("|     LINES: %-7d\n", lines);
        else if (y == 2) printf("|     LEVEL: %-7d\n", level);
        else printf("|\n");
    }
    printf("+--------------------+\n");
    printf("                           NEXT:\n");
    for (int row = 0; row < 4; ++row) {
        printf("                           ");
        for (int col = 0; col < 4; ++col)
            if (cell_at(next, 0, row, col)) put_colored("[]", next + 1); else fputs("  ", stdout);
        putchar('\n');
    }
    fflush(stdout);
}

static int drop_delay(int level) {
    int delay = 700 - (level - 1) * 55;
    return delay < 100 ? 100 : delay;
}

int main(void) {
    Piece current;
    int next, score = 0, lines = 0, level = 1, paused = 0;
    DWORD last_drop, now;

    console = GetStdHandle(STD_OUTPUT_HANDLE);
    srand((unsigned)time(NULL));
    system("cls");
    current = (Piece){WIDTH / 2 - 2, -1, rand() % 7, 0};
    next = rand() % 7;
    last_drop = GetTickCount();

    while (1) {
        now = GetTickCount();
        if (_kbhit()) {
            int key = _getch();
            Piece moved = current;
            if (key == 'q' || key == 'Q') break;
            if (key == 'p' || key == 'P') paused = !paused;
            if (!paused) {
                if (key == 'a' || key == 'A') --moved.x;
                else if (key == 'd' || key == 'D') ++moved.x;
                else if (key == 's' || key == 'S') ++moved.y;
                else if (key == 'w' || key == 'W') ++moved.rotation;
                else if (key == ' ') {
                    while (!collides(moved)) { current = moved; ++moved.y; score += 2; }
                    last_drop = 0;
                    continue;
                }
                if (!collides(moved)) current = moved;
            }
        }
        if (!paused && now - last_drop >= (DWORD)drop_delay(level)) {
            Piece fallen = current;
            ++fallen.y;
            if (!collides(fallen)) current = fallen;
            else {
                int cleared;
                lock_piece(current);
                cleared = clear_lines();
                if (cleared) {
                    static const int points[] = {0, 100, 300, 500, 800};
                    score += points[cleared] * level;
                    lines += cleared;
                    level = lines / 10 + 1;
                }
                current = (Piece){WIDTH / 2 - 2, -1, next, 0};
                next = rand() % 7;
                if (collides(current)) {
                    draw(current, next, score, lines, level);
                    printf("GAME OVER! Press any key to exit.\n");
                    _getch();
                    break;
                }
            }
            last_drop = now;
        }
        draw(current, next, score, lines, level);
        if (paused) printf("                           PAUSED\n");
        Sleep(FRAME_MS);
    }
    return 0;
}
