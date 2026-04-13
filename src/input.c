#include "input.h"

#ifdef _WIN32
#include <conio.h>

void input_init(void) {}
void input_shutdown(void) {}

char get_input(void) {
    // Windows: _kbhit() tells us whether a key is waiting. _getch() reads it
    // without requiring ENTER and without echoing it to the console.
    if (_kbhit()) return (char)_getch();
    return 0;
}

#else

#include <termios.h>
#include <unistd.h>

static struct termios g_old_termios;
static int g_termios_active = 0;

void input_init(void) {
    if (g_termios_active) return;

    if (tcgetattr(STDIN_FILENO, &g_old_termios) != 0) return;

    struct termios raw = g_old_termios;
    // ICANON: turn off line buffering (so we don't wait for ENTER)
    // ECHO: stop typed keys from being printed by the terminal itself
    raw.c_lflag &= (tcflag_t) ~(ICANON | ECHO);
    // Non-blocking read(): return immediately if no key is available.
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) return;
    g_termios_active = 1;
}

void input_shutdown(void) {
    if (!g_termios_active) return;
    // Always restore the terminal settings; otherwise your shell may remain in raw mode.
    tcsetattr(STDIN_FILENO, TCSANOW, &g_old_termios);
    g_termios_active = 0;
}

char get_input(void) {
    char c = 0;
    // With VMIN=0 and VTIME=0, read() returns:
    // - 1 when a byte is read
    // - 0 when no input is available
    ssize_t n = read(STDIN_FILENO, &c, 1);
    if (n == 1) return c;
    return 0;
}

#endif

