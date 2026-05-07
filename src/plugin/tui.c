/*
 * tui.c – ncurses interactive debugger for zzvm
 *
 * Layout:
 *   +--[ PROGRAM ]----------+--[ CODE ]--------+
 *   |  instruction listing  |  hex + mnemonics |
 *   |  (current highlighted)|  of code_mem     |
 *   +-----------------------+------------------+
 *   +--[ STACK ]------------+--[ DMEM ]--------+
 *   |  top-N bytes          |  address range   |
 *   +-----------------------+------------------+
 *   +--[ EXECUTION LOG ]----+--[ STATUS ]------+
 *   |  per-step diff        | IP / SP / FLAGS  |
 *   +-----------------------+------------------+
 *   [s] Step  [r] Run  [R] Reset  [q] Quit
 */

#include <ncurses.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <unistd.h>
#include <stdio.h>

#include <core/vm.h>
#include <core/instruction.h>
#include <core/opcodes.h>
#include <core/mem.h>

/* ── global VM state ────────────────────────────────────────────────────── */
static struct zzvm vm;
static qword       steps     = 0;
static int         halted    = 0;
static int         old_stdout = -1;

/* ── window handles ─────────────────────────────────────────────────────── */
static WINDOW *win_prog, *win_code, *win_stack, *win_dmem, *win_log, *win_status, *win_bar;

/* ── VM snapshot for diff-highlighting ──────────────────────────────────── */
typedef struct {
    qword ip_snap;
    qword sp_snap;
    qword flags_snap;
    byte  stack_snap[STACK_MEM_SIZE];
    byte  dmem_snap[DATA_MEM_SIZE];
} Snapshot;

static Snapshot prev;

/* ── display state ──────────────────────────────────────────────────────── */
static int dmem_base = 0;

#define LOG_LINES 64
static char log_buf[LOG_LINES][128];
static int  log_count = 0;

/* ── colour pairs ───────────────────────────────────────────────────────── */
#define CP_NORMAL   1
#define CP_HEADER   2
#define CP_HILITE   3
#define CP_CHANGED  4
#define CP_BORDER   5
#define CP_STATUS   6
#define CP_COMMENT  7

/* ── helpers ────────────────────────────────────────────────────────────── */
static void snapshot_save(Snapshot *s) {
    s->ip_snap    = vm.ip;
    s->sp_snap    = vm.sp;
    s->flags_snap = vm.flags;
    memcpy(s->stack_snap, vm.stack_mem, STACK_MEM_SIZE);
    memcpy(s->dmem_snap,  vm.data_mem,  DATA_MEM_SIZE);
}

static void log_push(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(log_buf[log_count % LOG_LINES], 127, fmt, ap);
    va_end(ap);
    log_count++;
}

/* stdout capture — redirects stdout to a pipe so PRINT output is logged */
static int capture_on = 0;
static int cap_pipe[2];

static void capture_start(void) {
    if (old_stdout < 0) return;
    fflush(stdout);
    pipe(cap_pipe);
    dup2(cap_pipe[1], STDOUT_FILENO);
    close(cap_pipe[1]);
    capture_on = 1;
}

static void capture_end(void) {
    if (!capture_on) return;
    fflush(stdout);
    dup2(old_stdout, STDOUT_FILENO);
    char buf[256];
    ssize_t n = read(cap_pipe[0], buf, sizeof(buf) - 1);
    close(cap_pipe[0]);
    capture_on = 0;
    if (n > 0) {
        buf[n] = '\0';
        size_t len = strlen(buf);
        if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0';
        log_push(">> %s", buf);
    }
}

/* ── instruction formatting ─────────────────────────────────────────────── */
static void fmt_instr(ptr offset, char *buf, size_t n) {
    struct instruction in = instr_fetch(&vm, offset);
    const char *name = opcode_name(in.opcode);
    word op = in.opcode;

    if (op == OP_NOP)                          { snprintf(buf, n, "nop"); return; }
    if (op == OP_HLT)                          { snprintf(buf, n, "hlt"); return; }

    if (op == OP_PRINT || op == OP_PRINTW ||
        op == OP_PRINTD || op == OP_PRINTQ)    { snprintf(buf, n, "%-7s [0x%04llx]", name, (unsigned long long)in.op1); return; }

    if (op >= OP_POP && op <= OP_POPQ)         { snprintf(buf, n, "%-7s [0x%04llx]", name, (unsigned long long)in.op1); return; }

    if (op == OP_PUSHI || op == OP_PUSHWI ||
        op == OP_PUSHDI || op == OP_PUSHQI)    { snprintf(buf, n, "%-7s #0x%04llx", name, (unsigned long long)in.op2); return; }

    if (op == OP_PUSH || op == OP_PUSHW ||
        op == OP_PUSHD || op == OP_PUSHQ)      { snprintf(buf, n, "%-7s [0x%04llx]", name, (unsigned long long)in.op1); return; }

    if (op >= OP_JMP && op <= OP_JNA)          { snprintf(buf, n, "%-7s 0x%04llx", name, (unsigned long long)in.op1); return; }
    if (op >= OP_MOV && op <= OP_MOVQ)         { snprintf(buf, n, "%-7s [0x%04llx], [0x%04llx]", name, (unsigned long long)in.op1, (unsigned long long)in.op2); return; }
    if (op >= OP_WRITE && op <= OP_WRITEQ)     { snprintf(buf, n, "%-7s [0x%04llx], #0x%04llx", name, (unsigned long long)in.op1, (unsigned long long)in.op2); return; }

    if ((op >= OP_ADD && op <= OP_ADDQ) ||
        (op >= OP_SUB && op <= OP_SUBQ) ||
        (op >= OP_MUL && op <= OP_MULQ) ||
        (op >= OP_DIV && op <= OP_DIVQ) ||
        (op >= OP_MOD && op <= OP_MODQ) ||
        (op >= OP_AND && op <= OP_ANDQ) ||
        (op >= OP_OR  && op <= OP_ORQ) ||
        (op >= OP_XOR && op <= OP_XORQ) ||
        (op >= OP_SHL && op <= OP_SHLQ) ||
        (op >= OP_SHR && op <= OP_SHRQ))       { snprintf(buf, n, "%-7s [0x%04llx], [0x%04llx]", name, (unsigned long long)in.op1, (unsigned long long)in.op2); return; }

    if ((op >= OP_ADDI && op <= OP_ADDQI) ||
        (op >= OP_SUBI && op <= OP_SUBQI) ||
        (op >= OP_MULI && op <= OP_MULQI) ||
        (op >= OP_DIVI && op <= OP_DIVQI) ||
        (op >= OP_MODI && op <= OP_MODQI) ||
        (op >= OP_ANDI && op <= OP_ANDQI) ||
        (op >= OP_ORI  && op <= OP_ORQI) ||
        (op >= OP_XORI && op <= OP_XORQI) ||
        (op >= OP_SHLI && op <= OP_SHLQI) ||
        (op >= OP_SHRI && op <= OP_SHRQI))     { snprintf(buf, n, "%-7s [0x%04llx], #0x%04llx", name, (unsigned long long)in.op1, (unsigned long long)in.op2); return; }

    if ((op >= OP_CMP  && op <= OP_CMPQ) ||
        (op >= OP_TEST && op <= OP_TESTQ))     { snprintf(buf, n, "%-7s [0x%04llx], [0x%04llx]", name, (unsigned long long)in.op1, (unsigned long long)in.op2); return; }

    if ((op >= OP_CMPI  && op <= OP_CMPQI) ||
        (op >= OP_TESTI && op <= OP_TESTQI))   { snprintf(buf, n, "%-7s [0x%04llx], #0x%04llx", name, (unsigned long long)in.op1, (unsigned long long)in.op2); return; }

    if (op == OP_FADD  || op == OP_FSUB  ||
        op == OP_FMUL  || op == OP_FDIV  ||
        op == OP_DFADD || op == OP_DFSUB ||
        op == OP_DFMUL || op == OP_DFDIV)     { snprintf(buf, n, "%-7s [0x%04llx], [0x%04llx]", name, (unsigned long long)in.op1, (unsigned long long)in.op2); return; }

    if (op == OP_FADDI  || op == OP_FSUBI  ||
        op == OP_FMULI  || op == OP_FDIVI  ||
        op == OP_DFADDI || op == OP_DFSUBI ||
        op == OP_DFMULI || op == OP_DFDIVI)   { snprintf(buf, n, "%-7s [0x%04llx], #0x%04llx", name, (unsigned long long)in.op1, (unsigned long long)in.op2); return; }

    snprintf(buf, n, "%-7s 0x%04llx, 0x%04llx", name,
             (unsigned long long)in.op1, (unsigned long long)in.op2);
}

static const char *op_name_short(ptr offset) {
    struct instruction in = instr_fetch(&vm, offset);
    return opcode_name(in.opcode);
}

/* ── VM reset (keeps code_mem) ──────────────────────────────────────────── */
static void vm_reset(void) {
    vm.ip     = 0;
    vm.sp     = STACK_MEM_SIZE;
    vm.flags  = 0;
    halted    = 0;
    steps     = 0;
    dmem_base = 0;
    memset(vm.data_mem,  0, DATA_MEM_SIZE);
    memset(vm.stack_mem, 0, STACK_MEM_SIZE);
    log_count = 0;
    snapshot_save(&prev);
    log_push("VM reset.");
}

/* ── single step ────────────────────────────────────────────────────────── */
static void vm_step(void) {
    if (halted || vm.ip >= CODE_MEM_SIZE) { halted = 1; return; }
    struct instruction in = instr_fetch(&vm, vm.ip);
    if (in.opcode == OP_HLT) {
        halted = 1;
        log_push("[0x%04llx] HLT  \u2014 stopped", (unsigned long long)vm.ip);
        return;
    }

    snapshot_save(&prev);
    ptr old_ip = vm.ip;
    char ibuf[64];
    fmt_instr(old_ip, ibuf, sizeof(ibuf));

    capture_start();
    int ret = instr_exec(&vm);
    capture_end();
    steps++;
    if (ret == 1) halted = 1;

    char diff[96] = "";
    if (vm.ip != prev.ip_snap && vm.ip != old_ip + instr_size()) {
        char tmp[48];
        snprintf(tmp, sizeof(tmp), " ip:0x%04llx->0x%04llx",
                 (unsigned long long)prev.ip_snap, (unsigned long long)vm.ip);
        strncat(diff, tmp, sizeof(diff)-strlen(diff)-1);
    }
    if (vm.sp != prev.sp_snap) {
        char tmp[32];
        snprintf(tmp, sizeof(tmp), " sp:%llu->%llu",
                 (unsigned long long)prev.sp_snap, (unsigned long long)vm.sp);
        strncat(diff, tmp, sizeof(diff)-strlen(diff)-1);
    }
    if (vm.flags != prev.flags_snap) {
        char tmp[32];
        snprintf(tmp, sizeof(tmp), " fl:%llu->%llu",
                 (unsigned long long)prev.flags_snap, (unsigned long long)vm.flags);
        strncat(diff, tmp, sizeof(diff)-strlen(diff)-1);
    }
    log_push("[0x%04llx] %-24s |%s", (unsigned long long)old_ip, ibuf,
             diff[0] ? diff : " (no change)");
}

/* ── draw helpers ───────────────────────────────────────────────────────── */
static void draw_border(WINDOW *w, const char *title) {
    wattron(w, COLOR_PAIR(CP_BORDER));
    box(w, 0, 0);
    wattroff(w, COLOR_PAIR(CP_BORDER));
    wattron(w, COLOR_PAIR(CP_HEADER) | A_BOLD);
    mvwprintw(w, 0, 2, " %s ", title);
    wattroff(w, COLOR_PAIR(CP_HEADER) | A_BOLD);
}

/* ── PROGRAM panel ──────────────────────────────────────────────────────── */
static void draw_prog(void) {
    werase(win_prog);
    draw_border(win_prog, "PROGRAM");
    int rows, cols;
    getmaxyx(win_prog, rows, cols);
    int visible = rows - 2;
    size_t isize = instr_size();
    int total = (int)(CODE_MEM_SIZE / isize);

    int cur = (int)(vm.ip / isize);
    int start = cur - visible / 2;
    if (start < 0) start = 0;
    if (start + visible > total) start = total - visible;
    if (start < 0) start = 0;

    for (int i = 0; i < visible && (start + i) < total; i++) {
        int idx = start + i;
        ptr offset = (ptr)idx * isize;
        char ibuf[48];
        fmt_instr(offset, ibuf, sizeof(ibuf));
        int is_cur = (idx == cur);

        if (is_cur && !halted) {
            wattron(win_prog, COLOR_PAIR(CP_HILITE) | A_BOLD);
            mvwprintw(win_prog, i + 1, 1, "\u25b6 %02d  %-*.*s", idx, cols - 8, cols - 8, ibuf);
            wattroff(win_prog, COLOR_PAIR(CP_HILITE) | A_BOLD);
        } else {
            wattron(win_prog, COLOR_PAIR(CP_NORMAL));
            mvwprintw(win_prog, i + 1, 1, "  %02d  %-*.*s", idx, cols - 8, cols - 8, ibuf);
            wattroff(win_prog, COLOR_PAIR(CP_NORMAL));
        }
    }
    if (halted) {
        wattron(win_prog, COLOR_PAIR(CP_CHANGED) | A_BOLD);
        mvwprintw(win_prog, rows - 1, 2, " HALTED ");
        wattroff(win_prog, COLOR_PAIR(CP_CHANGED) | A_BOLD);
    }
    wrefresh(win_prog);
}

/* ── CODE panel (raw hex + mnemonics) ──────────────────────────────────── */
static void draw_code(void) {
    werase(win_code);
    draw_border(win_code, "CODE");
    int rows, cols;
    getmaxyx(win_code, rows, cols);
    int visible = rows - 2;
    int hex_cols = cols - 9;
    if (hex_cols < 1) hex_cols = 1;
    int bytes_per_line = hex_cols / 3;
    if (bytes_per_line < 1) bytes_per_line = 1;
    if (bytes_per_line > 8) bytes_per_line = 8;

    ptr total_lines = (CODE_MEM_SIZE + (ptr)bytes_per_line - 1) / (ptr)bytes_per_line;
    ptr ip_line = vm.ip / (ptr)bytes_per_line;
    int start = (int)ip_line - visible / 2;
    if (start < 0) start = 0;
    if (start + visible > (int)total_lines) start = (int)total_lines - visible;
    if (start < 0) start = 0;

    for (int r = 0; r < visible && start + r < (int)total_lines; r++) {
        int line = start + r;
        ptr base = (ptr)line * (ptr)bytes_per_line;
        int is_ip = (base <= vm.ip && vm.ip < base + (ptr)bytes_per_line);
        int is_ib = (base % instr_size() == 0);

        if (is_ip && !halted) {
            wattron(win_code, COLOR_PAIR(CP_HILITE) | A_BOLD);
            mvwprintw(win_code, r + 1, 1, "\u25b6");
            wattroff(win_code, COLOR_PAIR(CP_HILITE) | A_BOLD);
        } else {
            mvwprintw(win_code, r + 1, 1, " ");
        }

        mvwprintw(win_code, r + 1, 2, "%04llx ", (unsigned long long)base);
        for (ptr b = 0; b < (ptr)bytes_per_line; b++) {
            if (base + b >= CODE_MEM_SIZE)
                mvwprintw(win_code, r + 1, 7 + (int)b * 3, "   ");
            else
                mvwprintw(win_code, r + 1, 7 + (int)b * 3, "%02x ", vm.code_mem[base + b]);
        }

        if (is_ib && base < CODE_MEM_SIZE) {
            const char *sname = op_name_short(base);
            int name_len = (int)strlen(sname);
            int max_name = cols - 8 - bytes_per_line * 3;
            if (max_name < 1) max_name = 1;
            if (name_len > max_name) name_len = max_name;
            if (is_ip && !halted)
                wattron(win_code, COLOR_PAIR(CP_HILITE) | A_BOLD);
            else
                wattron(win_code, COLOR_PAIR(CP_COMMENT));
            mvwprintw(win_code, r + 1, 8 + bytes_per_line * 3, "%.*s", name_len, sname);
            wattroff(win_code, COLOR_PAIR(CP_COMMENT));
            if (is_ip && !halted)
                wattroff(win_code, COLOR_PAIR(CP_HILITE) | A_BOLD);
        }
    }
    wrefresh(win_code);
}

/* ── STATUS panel (compact, bottom-right) ──────────────────────────────── */
static void draw_status_panel(void) {
    werase(win_status);
    draw_border(win_status, "STATUS");

    int r = 1;
    mvwprintw(win_status, r++, 2, "IP 0x%04llx", (unsigned long long)vm.ip);
    mvwprintw(win_status, r++, 2, "SP 0x%04llx", (unsigned long long)vm.sp);

    qword f = vm.flags;
    mvwprintw(win_status, r++, 2, "ZF=%d CF=%d", (int)((f>>0)&1), (int)((f>>1)&1));
    mvwprintw(win_status, r++, 2, "SF=%d OF=%d", (int)((f>>2)&1), (int)((f>>3)&1));

    mvwprintw(win_status, r++, 2, "Step %llu", (unsigned long long)steps);

    if (halted) {
        wattron(win_status, COLOR_PAIR(CP_CHANGED) | A_BOLD);
        mvwprintw(win_status, r++, 2, "HALTED");
        wattroff(win_status, COLOR_PAIR(CP_CHANGED) | A_BOLD);
    }
    wrefresh(win_status);
}

/* ── STACK panel ────────────────────────────────────────────────────────── */
static void draw_stack(void) {
    werase(win_stack);
    draw_border(win_stack, "STACK");
    int rows, cols;
    getmaxyx(win_stack, rows, cols);
    (void)cols;
    int visible = rows - 2;

    int top = (int)vm.sp - 1;
    for (int row = 0; row < visible; row++) {
        int addr = top - row;
        if (addr < 0) break;
        int chg = (vm.stack_mem[addr] != prev.stack_snap[addr]);
        int is_top = (addr == top);

        if (chg)        wattron(win_stack, COLOR_PAIR(CP_CHANGED) | A_BOLD);
        else if (is_top) wattron(win_stack, COLOR_PAIR(CP_HILITE));
        else            wattron(win_stack, COLOR_PAIR(CP_NORMAL));

        mvwprintw(win_stack, row + 1, 2, "[%4d] 0x%02x (%3d)%s",
                  addr, vm.stack_mem[addr], vm.stack_mem[addr],
                  is_top ? " \u2190sp" : "    ");

        if (chg)        wattroff(win_stack, COLOR_PAIR(CP_CHANGED) | A_BOLD);
        else if (is_top) wattroff(win_stack, COLOR_PAIR(CP_HILITE));
        else            wattroff(win_stack, COLOR_PAIR(CP_NORMAL));
    }
    if (vm.sp >= STACK_MEM_SIZE) {
        wattron(win_stack, COLOR_PAIR(CP_COMMENT));
        mvwprintw(win_stack, 1, 2, "(empty)");
        wattroff(win_stack, COLOR_PAIR(CP_COMMENT));
    }
    wrefresh(win_stack);
}

/* ── DMEM panel ─────────────────────────────────────────────────────────── */
static void draw_dmem(void) {
    werase(win_dmem);
    draw_border(win_dmem, "DMEM  (\u2191\u2193 scroll)");
    int rows, cols;
    getmaxyx(win_dmem, rows, cols);
    (void)cols;
    int visible = rows - 2;
    for (int row = 0; row < visible; row++) {
        int addr = dmem_base + row;
        if (addr >= DATA_MEM_SIZE) break;
        int chg = (vm.data_mem[addr] != prev.dmem_snap[addr]);
        if (chg) wattron(win_dmem, COLOR_PAIR(CP_CHANGED) | A_BOLD);
        else     wattron(win_dmem, COLOR_PAIR(CP_NORMAL));

        mvwprintw(win_dmem, row + 1, 2, "[%5d] 0x%02x (%3d) %s",
                  addr, vm.data_mem[addr], vm.data_mem[addr],
                  chg ? "\u2190" : " ");

        if (chg) wattroff(win_dmem, COLOR_PAIR(CP_CHANGED) | A_BOLD);
        else     wattroff(win_dmem, COLOR_PAIR(CP_NORMAL));
    }
    wrefresh(win_dmem);
}

/* ── LOG panel ──────────────────────────────────────────────────────────── */
static void draw_log(void) {
    werase(win_log);
    draw_border(win_log, "LOG");
    int rows, cols;
    getmaxyx(win_log, rows, cols);
    int visible = rows - 2;
    int max_w   = cols - 4;
    if (visible <= 0 || max_w <= 0) { wrefresh(win_log); return; }

    int total = log_count;
    int show  = total < visible ? total : visible;
    int first = total - show;

    for (int row = 0; row < show; row++) {
        int entry  = first + row;
        int slot   = entry % LOG_LINES;
        int is_last = (row == show - 1);

        char line[256];
        strncpy(line, log_buf[slot], sizeof(line) - 1);
        line[sizeof(line) - 1] = '\0';
        if ((int)strlen(line) > max_w) {
            line[max_w - 1] = '>';
            line[max_w]     = '\0';
        }

        if (is_last) wattron(win_log, COLOR_PAIR(CP_HILITE));
        else         wattron(win_log, COLOR_PAIR(CP_NORMAL));

        mvwprintw(win_log, row + 1, 2, "%-*s", max_w, line);

        if (is_last) wattroff(win_log, COLOR_PAIR(CP_HILITE));
        else         wattroff(win_log, COLOR_PAIR(CP_NORMAL));
    }
    wrefresh(win_log);
}

/* ── STATUS BAR ─────────────────────────────────────────────────────────── */
static void draw_bar(void) {
    werase(win_bar);
    wattron(win_bar, COLOR_PAIR(CP_STATUS) | A_BOLD);
    mvwprintw(win_bar, 0, 1,
        " [s/SPACE] Step   [r] Run   [R] Reset   [q/ESC] Quit ");
    wattroff(win_bar, COLOR_PAIR(CP_STATUS) | A_BOLD);
    wrefresh(win_bar);
}

/* ── full redraw ────────────────────────────────────────────────────────── */
static void redraw_all(void) {
    draw_prog();
    draw_code();
    draw_stack();
    draw_dmem();
    draw_log();
    draw_status_panel();
    draw_bar();
}

/* ── layout ─────────────────────────────────────────────────────────────── */
static void create_windows(void) {
    int rows, cols;
    getmaxyx(stdscr, rows, cols);

    int bar_h   = 1;
    int bot_h   = 6;
    int rest    = rows - bar_h - bot_h;
    if (rest < 4) rest = 4;
    int top_h   = rest * 55 / 100;
    if (top_h < 2) top_h = 2;
    int mid_h   = rest - top_h;
    if (mid_h < 2) mid_h = 2;

    int left_w  = cols * 50 / 100;
    int right_w = cols - left_w;

    int row0 = 0;
    int row1 = top_h;
    int row2 = top_h + mid_h;
    int row3 = top_h + mid_h + bot_h;

    win_prog   = newwin(top_h,  left_w,  row0, 0);
    win_code   = newwin(top_h,  right_w, row0, left_w);
    win_stack  = newwin(mid_h,  left_w,  row1, 0);
    win_dmem   = newwin(mid_h,  right_w, row1, left_w);
    win_log    = newwin(bot_h,  left_w,  row2, 0);
    win_status = newwin(bot_h,  right_w, row2, left_w);
    win_bar    = newwin(bar_h,  cols,    row3, 0);

    scrollok(win_prog,   FALSE);
    scrollok(win_code,   FALSE);
    scrollok(win_stack,  FALSE);
    scrollok(win_dmem,   FALSE);
    scrollok(win_log,    FALSE);
    scrollok(win_status, FALSE);
    scrollok(win_bar,    FALSE);
}

/* ── main loop ──────────────────────────────────────────────────────────── */
static void debug_loop(void) {
    int mode = 0;
    int ch;

    while (1) {
        redraw_all();
        if (halted) mode = 0;

        if (mode == 0) {
            ch = getch();
        } else {
            timeout(30);
            ch = getch();
            timeout(-1);
        }

        if (ch == 'q' || ch == 'Q' || ch == 27) break;

        if (ch == 's' || ch == ' ' || ch == '\n' || mode) {
            if (!halted) vm_step();
            if (mode == 0) ch = 0;
        }

        if (ch == 'r') mode = 1;
        if (ch == ' ') mode = 0;
        if (ch == 'R' || ch == 'S') { vm_reset(); mode = 0; }

        if (ch == KEY_UP)   { if (dmem_base > 0) dmem_base--; }
        if (ch == KEY_DOWN) { if (dmem_base < DATA_MEM_SIZE - 1) dmem_base++; }
    }
}

/* ── entry point ────────────────────────────────────────────────────────── */
int main(int argc, char **argv) {
    memset(&vm, 0, sizeof(vm));
    vm_init(&vm, 0);
    vm.sp = STACK_MEM_SIZE;

    if (argc > 1) {
        FILE *f = fopen(argv[1], "rb");
        if (!f) { fprintf(stderr, "cannot open %s\n", argv[1]); return 1; }
        size_t n = fread(vm.code_mem, 1, CODE_MEM_SIZE, f);
        fclose(f);
        (void)n;
    }

    old_stdout = dup(STDOUT_FILENO);
    if (old_stdout < 0) { perror("dup"); return 1; }

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);

    if (has_colors()) {
        start_color();
        init_pair(CP_NORMAL,  COLOR_WHITE,   COLOR_BLACK);
        init_pair(CP_HEADER,  COLOR_CYAN,    COLOR_BLACK);
        init_pair(CP_HILITE,  COLOR_GREEN,   COLOR_BLACK);
        init_pair(CP_CHANGED, COLOR_YELLOW,  COLOR_BLACK);
        init_pair(CP_BORDER,  COLOR_BLUE,    COLOR_BLACK);
        init_pair(CP_STATUS,  COLOR_BLACK,   COLOR_WHITE);
        init_pair(CP_COMMENT, COLOR_MAGENTA, COLOR_BLACK);
    }

    snapshot_save(&prev);
    log_push("VM started. IP = 0x%04llx", (unsigned long long)vm.ip);

    create_windows();
    debug_loop();

    delwin(win_prog);
    delwin(win_code);
    delwin(win_stack);
    delwin(win_dmem);
    delwin(win_log);
    delwin(win_status);
    delwin(win_bar);
    endwin();

    if (old_stdout >= 0) close(old_stdout);
    return 0;
}
