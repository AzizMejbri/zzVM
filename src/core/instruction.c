#include <core/instruction.h>
#include <core/opcodes.h>
#include <core/mem.h>
#include <string.h>
#include <stdio.h>

static const char *names[OP_COUNT] = {
  [OP_NOP]     = "nop",
  [OP_HLT]     = "hlt",
  [OP_MOV]     = "mov",
  [OP_MOVW]    = "movw",
  [OP_MOVD]    = "movd",
  [OP_MOVQ]    = "movq",
  [OP_WRITE]   = "write",
  [OP_WRITEW]  = "writew",
  [OP_WRITED]  = "writed",
  [OP_WRITEQ]  = "writeq",
  [OP_PRINT]   = "print",
  [OP_PRINTW]  = "printw",
  [OP_PRINTD]  = "printd",
  [OP_PRINTQ]  = "printq",
  [OP_JMP]     = "jmp",
  [OP_JZ]      = "jz",
  [OP_JNZ]     = "jnz",
  [OP_JE]      = "je",
  [OP_JNE]     = "jne",
  [OP_JB]      = "jb",
  [OP_JNB]     = "jnb",
  [OP_JA]      = "ja",
  [OP_JNA]     = "jna",
  [OP_ADD]     = "add",
  [OP_ADDI]    = "addi",
  [OP_ADDW]    = "addw",
  [OP_ADDWI]   = "addwi",
  [OP_ADDD]    = "addd",
  [OP_ADDDI]   = "adddi",
  [OP_ADDQ]    = "addq",
  [OP_ADDQI]   = "addqi",
  [OP_SUB]     = "sub",
  [OP_SUBI]    = "subi",
  [OP_SUBW]    = "subw",
  [OP_SUBWI]   = "subwi",
  [OP_SUBD]    = "subd",
  [OP_SUBDI]   = "subdi",
  [OP_SUBQ]    = "subq",
  [OP_SUBQI]   = "subqi",
  [OP_MUL]     = "mul",
  [OP_MULI]    = "muli",
  [OP_MULW]    = "mulw",
  [OP_MULWI]   = "mulwi",
  [OP_MULD]    = "muld",
  [OP_MULDI]   = "muldi",
  [OP_MULQ]    = "mulq",
  [OP_MULQI]   = "mulqi",
  [OP_DIV]     = "div",
  [OP_DIVI]    = "divi",
  [OP_DIVW]    = "divw",
  [OP_DIVWI]   = "divwi",
  [OP_DIVD]    = "divd",
  [OP_DIVDI]   = "divdi",
  [OP_DIVQ]    = "divq",
  [OP_DIVQI]   = "divqi",
  [OP_MOD]     = "mod",
  [OP_MODI]    = "modi",
  [OP_MODW]    = "modw",
  [OP_MODWI]   = "modwi",
  [OP_MODD]    = "modd",
  [OP_MODDI]   = "moddi",
  [OP_MODQ]    = "modq",
  [OP_MODQI]   = "modqi",
  [OP_AND]     = "and",
  [OP_ANDI]    = "andi",
  [OP_ANDW]    = "andw",
  [OP_ANDWI]   = "andwi",
  [OP_ANDD]    = "andd",
  [OP_ANDDI]   = "anddi",
  [OP_ANDQ]    = "andq",
  [OP_ANDQI]   = "andqi",
  [OP_OR]      = "or",
  [OP_ORI]     = "ori",
  [OP_ORW]     = "orw",
  [OP_ORWI]    = "orwi",
  [OP_ORD]     = "ord",
  [OP_ORDI]    = "ordi",
  [OP_ORQ]     = "orq",
  [OP_ORQI]    = "orqi",
  [OP_XOR]     = "xor",
  [OP_XORI]    = "xori",
  [OP_XORW]    = "xorw",
  [OP_XORWI]   = "xorwi",
  [OP_XORD]    = "xord",
  [OP_XORDI]   = "xordi",
  [OP_XORQ]    = "xorq",
  [OP_XORQI]   = "xorqi",
  [OP_SHL]     = "shl",
  [OP_SHLI]    = "shli",
  [OP_SHLW]    = "shlw",
  [OP_SHLWI]   = "shlwi",
  [OP_SHLD]    = "shld",
  [OP_SHLDI]   = "shldi",
  [OP_SHLQ]    = "shlq",
  [OP_SHLQI]   = "shlqi",
  [OP_SHR]     = "shr",
  [OP_SHRI]    = "shri",
  [OP_SHRW]    = "shrw",
  [OP_SHRWI]   = "shrwi",
  [OP_SHRD]    = "shrd",
  [OP_SHRDI]   = "shrdi",
  [OP_SHRQ]    = "shrq",
  [OP_SHRQI]   = "shrqi",
  [OP_CMP]     = "cmp",
  [OP_CMPI]    = "cmpi",
  [OP_CMPW]    = "cmpw",
  [OP_CMPWI]   = "cmpwi",
  [OP_CMPD]    = "cmpd",
  [OP_CMPDI]   = "cmpdi",
  [OP_CMPQ]    = "cmpq",
  [OP_CMPQI]   = "cmpqi",
  [OP_TEST]    = "test",
  [OP_TESTI]   = "testi",
  [OP_TESTW]   = "testw",
  [OP_TESTWI]  = "testwi",
  [OP_TESTD]   = "testd",
  [OP_TESTDI]  = "testdi",
  [OP_TESTQ]   = "testq",
  [OP_TESTQI]  = "testqi",
  [OP_FADD]    = "fadd",
  [OP_FADDI]   = "faddi",
  [OP_FSUB]    = "fsub",
  [OP_FSUBI]   = "fsubi",
  [OP_FMUL]    = "fmul",
  [OP_FMULI]   = "fmuli",
  [OP_FDIV]    = "fdiv",
  [OP_FDIVI]   = "fdivi",
  [OP_DFADD]   = "dfadd",
  [OP_DFADDI]  = "dfaddi",
  [OP_DFSUB]   = "dfsub",
  [OP_DFSUBI]  = "dfsubi",
  [OP_DFMUL]   = "dfmul",
  [OP_DFMULI]  = "dfmuli",
  [OP_DFDIV]   = "dfdiv",
  [OP_DFDIVI]  = "dfdivi",
  [OP_PUSH]    = "push",
  [OP_PUSHI]   = "pushi",
  [OP_PUSHW]   = "pushw",
  [OP_PUSHWI]  = "pushwi",
  [OP_PUSHD]   = "pushd",
  [OP_PUSHDI]  = "pushdi",
  [OP_PUSHQ]   = "pushq",
  [OP_PUSHQI]  = "pushqi",
  [OP_POP]     = "pop",
  [OP_POPW]    = "popw",
  [OP_POPD]    = "popd",
  [OP_POPQ]    = "popq",
};

const char *opcode_name(word opcode) {
  if (opcode < OP_COUNT) return names[opcode];
  return "???";
}

struct instruction instr_fetch(const struct zzvm *vm, ptr offset) {
  struct instruction instr;
  memcpy(&instr, &vm->code_mem[offset], sizeof(instr));
  return instr;
}

void instr_store(struct zzvm *vm, ptr offset, struct instruction instr) {
  memcpy(&vm->code_mem[offset], &instr, sizeof(instr));
}

size_t instr_size(void) {
  return sizeof(struct instruction);
}

ptr instr_next(ptr offset) {
  return offset + sizeof(struct instruction);
}

/* ─── flag helpers ─────────────────────────────────────────── */

#define FLAG_ZF  (1ULL << 0)
#define FLAG_CF  (1ULL << 1)
#define FLAG_SF  (1ULL << 2)
#define FLAG_OF  (1ULL << 3)
#define FLAG_HLT (1ULL << 4)

static void flags_basic(struct zzvm *vm, qword r, int bits) {
  qword msb = 1ULL << (bits - 1);
  vm->flags &= ~(FLAG_ZF | FLAG_SF);
  if (r == 0)                      vm->flags |= FLAG_ZF;
  if (r & msb)                     vm->flags |= FLAG_SF;
}

static void flags_arith(struct zzvm *vm, qword r, qword a, qword b, int bits, int sub) {
  qword msb = 1ULL << (bits - 1);
  qword mask = (bits == 64) ? ~0ULL : ((1ULL << bits) - 1);
  vm->flags &= ~(FLAG_ZF | FLAG_SF | FLAG_CF | FLAG_OF);
  if ((r & mask) == 0)             vm->flags |= FLAG_ZF;
  if (r & msb)                     vm->flags |= FLAG_SF;
  if (sub) {
    if ((a & mask) < (b & mask))   vm->flags |= FLAG_CF;
    if (((a ^ b) & (a ^ r)) & msb) vm->flags |= FLAG_OF;
  } else {
    if ((r & mask) < (a & mask))   vm->flags |= FLAG_CF;
    if ((~(a ^ b) & (a ^ r)) & msb) vm->flags |= FLAG_OF;
  }
}

static void flags_cmp(struct zzvm *vm, qword a, qword b, int bits) {
  /* cmp a,b  →  a - b, flags only (no result written) */
  qword msb = 1ULL << (bits - 1);
  qword mask = (bits == 64) ? ~0ULL : ((1ULL << bits) - 1);
  qword r = (a & mask) - (b & mask);
  vm->flags &= ~(FLAG_ZF | FLAG_SF | FLAG_CF | FLAG_OF);
  if ((r & mask) == 0)             vm->flags |= FLAG_ZF;
  if (r & msb)                     vm->flags |= FLAG_SF;
  if ((a & mask) < (b & mask))     vm->flags |= FLAG_CF;
  if (((a ^ b) & (a ^ r)) & msb)   vm->flags |= FLAG_OF;
}

/* ─── arithmetic / logic macros ────────────────────────────── */

#define ARITH_MM(op, cop, type, rfn, wfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = rfn(vm, instr.op2); type r = a cop b; wfn(vm, instr.op1, r); flags_arith(vm, r, a, b, bits, 0); vm->ip = instr_next(vm->ip); break; }

#define ARITH_MI(op, cop, type, rfn, wfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = (type)(instr.op2); type r = a cop b; wfn(vm, instr.op1, r); flags_arith(vm, r, a, b, bits, 0); vm->ip = instr_next(vm->ip); break; }

#define ARITH_MM_SUB(op, cop, type, rfn, wfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = rfn(vm, instr.op2); type r = a cop b; wfn(vm, instr.op1, r); flags_arith(vm, r, a, b, bits, 1); vm->ip = instr_next(vm->ip); break; }

#define ARITH_MI_SUB(op, cop, type, rfn, wfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = (type)(instr.op2); type r = a cop b; wfn(vm, instr.op1, r); flags_arith(vm, r, a, b, bits, 1); vm->ip = instr_next(vm->ip); break; }

#define LOGIC_MM(op, cop, type, rfn, wfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = rfn(vm, instr.op2); type r = a cop b; wfn(vm, instr.op1, r); flags_basic(vm, r, bits); vm->ip = instr_next(vm->ip); break; }

#define LOGIC_MI(op, cop, type, rfn, wfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = (type)(instr.op2); type r = a cop b; wfn(vm, instr.op1, r); flags_basic(vm, r, bits); vm->ip = instr_next(vm->ip); break; }

#define SHIFT_MM(op, cop, type, rfn, wfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = rfn(vm, instr.op2); type r = a cop (b & (bits - 1)); wfn(vm, instr.op1, r); flags_basic(vm, r, bits); vm->ip = instr_next(vm->ip); break; }

#define SHIFT_MI(op, cop, type, rfn, wfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = (type)(instr.op2); type r = a cop (b & (bits - 1)); wfn(vm, instr.op1, r); flags_basic(vm, r, bits); vm->ip = instr_next(vm->ip); break; }

#define DIV_MM(op, cop, type, rfn, wfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = rfn(vm, instr.op2); if (b == 0) { vm->flags |= FLAG_HLT; return 1; } type r = a cop b; wfn(vm, instr.op1, r); flags_basic(vm, r, bits); vm->ip = instr_next(vm->ip); break; }

#define DIV_MI(op, cop, type, rfn, wfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = (type)(instr.op2); if (b == 0) { vm->flags |= FLAG_HLT; return 1; } type r = a cop b; wfn(vm, instr.op1, r); flags_basic(vm, r, bits); vm->ip = instr_next(vm->ip); break; }

#define CMP_MM(op, type, rfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = rfn(vm, instr.op2); flags_cmp(vm, a, b, bits); vm->ip = instr_next(vm->ip); break; }

#define CMP_MI(op, type, rfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = (type)(instr.op2); flags_cmp(vm, a, b, bits); vm->ip = instr_next(vm->ip); break; }

#define TEST_MM(op, type, rfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = rfn(vm, instr.op2); qword r = (qword)(a & b); flags_basic(vm, r, bits); vm->ip = instr_next(vm->ip); break; }

#define TEST_MI(op, type, rfn, bits) \
  case OP_##op: { type a = rfn(vm, instr.op1); type b = (type)(instr.op2); qword r = (qword)(a & b); flags_basic(vm, r, bits); vm->ip = instr_next(vm->ip); break; }

/* ─── instr_exec ───────────────────────────────────────────── */

int instr_exec(struct zzvm *vm) {
  struct instruction instr = instr_fetch(vm, vm->ip);

  switch (instr.opcode) {

  /* ── control ─────────────────────────────────────────── */
  case OP_NOP:
    vm->ip = instr_next(vm->ip);
    return 0;

  case OP_HLT:
    vm->flags |= FLAG_HLT;
    return 1;

  /* ── move  (mem, mem) ────────────────────────────────── */
  case OP_MOV:   dwrite_byte(vm,  instr.op1, dread_byte(vm,  instr.op2));  vm->ip = instr_next(vm->ip); return 0;
  case OP_MOVW:  dwrite_word(vm, instr.op1, dread_word(vm, instr.op2));  vm->ip = instr_next(vm->ip); return 0;
  case OP_MOVD:  dwrite_dword(vm, instr.op1, dread_dword(vm, instr.op2)); vm->ip = instr_next(vm->ip); return 0;
  case OP_MOVQ:  dwrite_qword(vm, instr.op1, dread_qword(vm, instr.op2)); vm->ip = instr_next(vm->ip); return 0;

  /* ── write  (mem, imm) ───────────────────────────────── */
  case OP_WRITE:  dwrite_byte(vm,  instr.op1, (byte)(instr.op2));   vm->ip = instr_next(vm->ip); return 0;
  case OP_WRITEW: dwrite_word(vm, instr.op1, (word)(instr.op2));   vm->ip = instr_next(vm->ip); return 0;
  case OP_WRITED: dwrite_dword(vm, instr.op1, (dword)(instr.op2)); vm->ip = instr_next(vm->ip); return 0;
  case OP_WRITEQ: dwrite_qword(vm, instr.op1, instr.op2);          vm->ip = instr_next(vm->ip); return 0;

  /* ── print  (mem) ────────────────────────────────────── */
  case OP_PRINT:
    printf("%u\n", (unsigned)dread_byte(vm, instr.op1));
    vm->ip = instr_next(vm->ip);
    return 0;
  case OP_PRINTW:
    printf("%u\n", (unsigned)dread_word(vm, instr.op1));
    vm->ip = instr_next(vm->ip);
    return 0;
  case OP_PRINTD:
    printf("%u\n", (unsigned)dread_dword(vm, instr.op1));
    vm->ip = instr_next(vm->ip);
    return 0;
  case OP_PRINTQ:
    printf("%llu\n", (unsigned long long)dread_qword(vm, instr.op1));
    vm->ip = instr_next(vm->ip);
    return 0;

  /* ── jumps  (cmem) ───────────────────────────────────── */
  case OP_JMP:
    vm->ip = instr.op1;
    return 0;
  case OP_JZ:
    vm->ip = (vm->flags & FLAG_ZF) ? instr.op1 : instr_next(vm->ip);
    return 0;
  case OP_JNZ:
    vm->ip = (vm->flags & FLAG_ZF) ? instr_next(vm->ip) : instr.op1;
    return 0;
  case OP_JE:
    vm->ip = (vm->flags & FLAG_ZF) ? instr.op1 : instr_next(vm->ip);
    return 0;
  case OP_JNE:
    vm->ip = (vm->flags & FLAG_ZF) ? instr_next(vm->ip) : instr.op1;
    return 0;
  case OP_JB:
    vm->ip = (vm->flags & FLAG_CF) ? instr.op1 : instr_next(vm->ip);
    return 0;
  case OP_JNB:
    vm->ip = (vm->flags & FLAG_CF) ? instr_next(vm->ip) : instr.op1;
    return 0;
  case OP_JA:
    vm->ip = ((vm->flags & (FLAG_CF | FLAG_ZF)) == 0) ? instr.op1 : instr_next(vm->ip);
    return 0;
  case OP_JNA:
    vm->ip = ((vm->flags & (FLAG_CF | FLAG_ZF)) != 0) ? instr.op1 : instr_next(vm->ip);
    return 0;

  /* ── integer add ─────────────────────────────────────── */
  ARITH_MM(ADD,   +, byte,  dread_byte,   dwrite_byte,   8)
  ARITH_MI(ADDI,  +, byte,  dread_byte,   dwrite_byte,   8)
  ARITH_MM(ADDW,  +, word,  dread_word,   dwrite_word,   16)
  ARITH_MI(ADDWI, +, word,  dread_word,   dwrite_word,   16)
  ARITH_MM(ADDD,  +, dword, dread_dword,  dwrite_dword,  32)
  ARITH_MI(ADDDI, +, dword, dread_dword,  dwrite_dword,  32)
  ARITH_MM(ADDQ,  +, qword, dread_qword,  dwrite_qword,  64)
  ARITH_MI(ADDQI, +, qword, dread_qword,  dwrite_qword,  64)

  /* ── integer sub ─────────────────────────────────────── */
  ARITH_MM_SUB(SUB,   -, byte,  dread_byte,   dwrite_byte,   8)
  ARITH_MI_SUB(SUBI,  -, byte,  dread_byte,   dwrite_byte,   8)
  ARITH_MM_SUB(SUBW,  -, word,  dread_word,   dwrite_word,   16)
  ARITH_MI_SUB(SUBWI, -, word,  dread_word,   dwrite_word,   16)
  ARITH_MM_SUB(SUBD,  -, dword, dread_dword,  dwrite_dword,  32)
  ARITH_MI_SUB(SUBDI, -, dword, dread_dword,  dwrite_dword,  32)
  ARITH_MM_SUB(SUBQ,  -, qword, dread_qword,  dwrite_qword,  64)
  ARITH_MI_SUB(SUBQI, -, qword, dread_qword,  dwrite_qword,  64)

  /* ── integer mul ─────────────────────────────────────── */
  LOGIC_MM(MUL,   *, byte,  dread_byte,   dwrite_byte,   8)
  LOGIC_MI(MULI,  *, byte,  dread_byte,   dwrite_byte,   8)
  LOGIC_MM(MULW,  *, word,  dread_word,   dwrite_word,   16)
  LOGIC_MI(MULWI, *, word,  dread_word,   dwrite_word,   16)
  LOGIC_MM(MULD,  *, dword, dread_dword,  dwrite_dword,  32)
  LOGIC_MI(MULDI, *, dword, dread_dword,  dwrite_dword,  32)
  LOGIC_MM(MULQ,  *, qword, dread_qword,  dwrite_qword,  64)
  LOGIC_MI(MULQI, *, qword, dread_qword,  dwrite_qword,  64)

  /* ── integer div ─────────────────────────────────────── */
  DIV_MM(DIV,   /, byte,  dread_byte,   dwrite_byte,   8)
  DIV_MI(DIVI,  /, byte,  dread_byte,   dwrite_byte,   8)
  DIV_MM(DIVW,  /, word,  dread_word,   dwrite_word,   16)
  DIV_MI(DIVWI, /, word,  dread_word,   dwrite_word,   16)
  DIV_MM(DIVD,  /, dword, dread_dword,  dwrite_dword,  32)
  DIV_MI(DIVDI, /, dword, dread_dword,  dwrite_dword,  32)
  DIV_MM(DIVQ,  /, qword, dread_qword,  dwrite_qword,  64)
  DIV_MI(DIVQI, /, qword, dread_qword,  dwrite_qword,  64)

  /* ── integer mod ─────────────────────────────────────── */
  DIV_MM(MOD,   %, byte,  dread_byte,   dwrite_byte,   8)
  DIV_MI(MODI,  %, byte,  dread_byte,   dwrite_byte,   8)
  DIV_MM(MODW,  %, word,  dread_word,   dwrite_word,   16)
  DIV_MI(MODWI, %, word,  dread_word,   dwrite_word,   16)
  DIV_MM(MODD,  %, dword, dread_dword,  dwrite_dword,  32)
  DIV_MI(MODDI, %, dword, dread_dword,  dwrite_dword,  32)
  DIV_MM(MODQ,  %, qword, dread_qword,  dwrite_qword,  64)
  DIV_MI(MODQI, %, qword, dread_qword,  dwrite_qword,  64)

  /* ── bitwise and ─────────────────────────────────────── */
  LOGIC_MM(AND,   &, byte,  dread_byte,   dwrite_byte,   8)
  LOGIC_MI(ANDI,  &, byte,  dread_byte,   dwrite_byte,   8)
  LOGIC_MM(ANDW,  &, word,  dread_word,   dwrite_word,   16)
  LOGIC_MI(ANDWI, &, word,  dread_word,   dwrite_word,   16)
  LOGIC_MM(ANDD,  &, dword, dread_dword,  dwrite_dword,  32)
  LOGIC_MI(ANDDI, &, dword, dread_dword,  dwrite_dword,  32)
  LOGIC_MM(ANDQ,  &, qword, dread_qword,  dwrite_qword,  64)
  LOGIC_MI(ANDQI, &, qword, dread_qword,  dwrite_qword,  64)

  /* ── bitwise or ──────────────────────────────────────── */
  LOGIC_MM(OR,   |, byte,  dread_byte,   dwrite_byte,   8)
  LOGIC_MI(ORI,  |, byte,  dread_byte,   dwrite_byte,   8)
  LOGIC_MM(ORW,  |, word,  dread_word,   dwrite_word,   16)
  LOGIC_MI(ORWI, |, word,  dread_word,   dwrite_word,   16)
  LOGIC_MM(ORD,  |, dword, dread_dword,  dwrite_dword,  32)
  LOGIC_MI(ORDI, |, dword, dread_dword,  dwrite_dword,  32)
  LOGIC_MM(ORQ,  |, qword, dread_qword,  dwrite_qword,  64)
  LOGIC_MI(ORQI, |, qword, dread_qword,  dwrite_qword,  64)

  /* ── bitwise xor ─────────────────────────────────────── */
  LOGIC_MM(XOR,   ^, byte,  dread_byte,   dwrite_byte,   8)
  LOGIC_MI(XORI,  ^, byte,  dread_byte,   dwrite_byte,   8)
  LOGIC_MM(XORW,  ^, word,  dread_word,   dwrite_word,   16)
  LOGIC_MI(XORWI, ^, word,  dread_word,   dwrite_word,   16)
  LOGIC_MM(XORD,  ^, dword, dread_dword,  dwrite_dword,  32)
  LOGIC_MI(XORDI, ^, dword, dread_dword,  dwrite_dword,  32)
  LOGIC_MM(XORQ,  ^, qword, dread_qword,  dwrite_qword,  64)
  LOGIC_MI(XORQI, ^, qword, dread_qword,  dwrite_qword,  64)

  /* ── shift left ──────────────────────────────────────── */
  SHIFT_MM(SHL,   <<, byte,  dread_byte,   dwrite_byte,   8)
  SHIFT_MI(SHLI,  <<, byte,  dread_byte,   dwrite_byte,   8)
  SHIFT_MM(SHLW,  <<, word,  dread_word,   dwrite_word,   16)
  SHIFT_MI(SHLWI, <<, word,  dread_word,   dwrite_word,   16)
  SHIFT_MM(SHLD,  <<, dword, dread_dword,  dwrite_dword,  32)
  SHIFT_MI(SHLDI, <<, dword, dread_dword,  dwrite_dword,  32)
  SHIFT_MM(SHLQ,  <<, qword, dread_qword,  dwrite_qword,  64)
  SHIFT_MI(SHLQI, <<, qword, dread_qword,  dwrite_qword,  64)

  /* ── shift right ─────────────────────────────────────── */
  SHIFT_MM(SHR,   >>, byte,  dread_byte,   dwrite_byte,   8)
  SHIFT_MI(SHRI,  >>, byte,  dread_byte,   dwrite_byte,   8)
  SHIFT_MM(SHRW,  >>, word,  dread_word,   dwrite_word,   16)
  SHIFT_MI(SHRWI, >>, word,  dread_word,   dwrite_word,   16)
  SHIFT_MM(SHRD,  >>, dword, dread_dword,  dwrite_dword,  32)
  SHIFT_MI(SHRDI, >>, dword, dread_dword,  dwrite_dword,  32)
  SHIFT_MM(SHRQ,  >>, qword, dread_qword,  dwrite_qword,  64)
  SHIFT_MI(SHRQI, >>, qword, dread_qword,  dwrite_qword,  64)

  /* ── compare ─────────────────────────────────────────── */
  CMP_MM(CMP,   byte,  dread_byte,   8)
  CMP_MI(CMPI,  byte,  dread_byte,   8)
  CMP_MM(CMPW,  word,  dread_word,   16)
  CMP_MI(CMPWI, word,  dread_word,   16)
  CMP_MM(CMPD,  dword, dread_dword,  32)
  CMP_MI(CMPDI, dword, dread_dword,  32)
  CMP_MM(CMPQ,  qword, dread_qword,  64)
  CMP_MI(CMPQI, qword, dread_qword,  64)

  /* ── test ────────────────────────────────────────────── */
  TEST_MM(TEST,   byte,  dread_byte,   8)
  TEST_MI(TESTI,  byte,  dread_byte,   8)
  TEST_MM(TESTW,  word,  dread_word,   16)
  TEST_MI(TESTWI, word,  dread_word,   16)
  TEST_MM(TESTD,  dword, dread_dword,  32)
  TEST_MI(TESTDI, dword, dread_dword,  32)
  TEST_MM(TESTQ,  qword, dread_qword,  64)
  TEST_MI(TESTQI, qword, dread_qword,  64)

  /* ── stack push  (mem) / (imm) ──────────────────────────── */
  case OP_PUSH: {
    if (vm->sp < 1) { vm->flags |= FLAG_HLT; return 1; }
    byte val = dread_byte(vm, instr.op1);
    vm->sp -= 1;
    vm->stack_mem[vm->sp] = val;
    vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_PUSHI: {
    if (vm->sp < 1) { vm->flags |= FLAG_HLT; return 1; }
    byte val = (byte)(instr.op2);
    vm->sp -= 1;
    vm->stack_mem[vm->sp] = val;
    vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_PUSHW: {
    if (vm->sp < 2) { vm->flags |= FLAG_HLT; return 1; }
    word val = dread_word(vm, instr.op1);
    vm->sp -= 2;
    vm->stack_mem[vm->sp]     = (byte)(val & 0xff);
    vm->stack_mem[vm->sp + 1] = (byte)((val >> 8) & 0xff);
    vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_PUSHWI: {
    if (vm->sp < 2) { vm->flags |= FLAG_HLT; return 1; }
    word val = (word)(instr.op2);
    vm->sp -= 2;
    vm->stack_mem[vm->sp]     = (byte)(val & 0xff);
    vm->stack_mem[vm->sp + 1] = (byte)((val >> 8) & 0xff);
    vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_PUSHD: {
    if (vm->sp < 4) { vm->flags |= FLAG_HLT; return 1; }
    dword val = dread_dword(vm, instr.op1);
    vm->sp -= 4;
    vm->stack_mem[vm->sp]     = (byte)(val & 0xff);
    vm->stack_mem[vm->sp + 1] = (byte)((val >> 8) & 0xff);
    vm->stack_mem[vm->sp + 2] = (byte)((val >> 16) & 0xff);
    vm->stack_mem[vm->sp + 3] = (byte)((val >> 24) & 0xff);
    vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_PUSHDI: {
    if (vm->sp < 4) { vm->flags |= FLAG_HLT; return 1; }
    dword val = (dword)(instr.op2);
    vm->sp -= 4;
    vm->stack_mem[vm->sp]     = (byte)(val & 0xff);
    vm->stack_mem[vm->sp + 1] = (byte)((val >> 8) & 0xff);
    vm->stack_mem[vm->sp + 2] = (byte)((val >> 16) & 0xff);
    vm->stack_mem[vm->sp + 3] = (byte)((val >> 24) & 0xff);
    vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_PUSHQ: {
    if (vm->sp < 8) { vm->flags |= FLAG_HLT; return 1; }
    qword val = dread_qword(vm, instr.op1);
    vm->sp -= 8;
    vm->stack_mem[vm->sp]     = (byte)(val & 0xff);
    vm->stack_mem[vm->sp + 1] = (byte)((val >> 8) & 0xff);
    vm->stack_mem[vm->sp + 2] = (byte)((val >> 16) & 0xff);
    vm->stack_mem[vm->sp + 3] = (byte)((val >> 24) & 0xff);
    vm->stack_mem[vm->sp + 4] = (byte)((val >> 32) & 0xff);
    vm->stack_mem[vm->sp + 5] = (byte)((val >> 40) & 0xff);
    vm->stack_mem[vm->sp + 6] = (byte)((val >> 48) & 0xff);
    vm->stack_mem[vm->sp + 7] = (byte)((val >> 56) & 0xff);
    vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_PUSHQI: {
    if (vm->sp < 8) { vm->flags |= FLAG_HLT; return 1; }
    qword val = instr.op2;
    vm->sp -= 8;
    vm->stack_mem[vm->sp]     = (byte)(val & 0xff);
    vm->stack_mem[vm->sp + 1] = (byte)((val >> 8) & 0xff);
    vm->stack_mem[vm->sp + 2] = (byte)((val >> 16) & 0xff);
    vm->stack_mem[vm->sp + 3] = (byte)((val >> 24) & 0xff);
    vm->stack_mem[vm->sp + 4] = (byte)((val >> 32) & 0xff);
    vm->stack_mem[vm->sp + 5] = (byte)((val >> 40) & 0xff);
    vm->stack_mem[vm->sp + 6] = (byte)((val >> 48) & 0xff);
    vm->stack_mem[vm->sp + 7] = (byte)((val >> 56) & 0xff);
    vm->ip = instr_next(vm->ip); return 0;
  }

  /* ── stack pop  (mem) ──────────────────────────────────── */
  case OP_POP: {
    if (vm->sp + 1 > STACK_MEM_SIZE) { vm->flags |= FLAG_HLT; return 1; }
    byte val = vm->stack_mem[vm->sp];
    vm->sp += 1;
    dwrite_byte(vm, instr.op1, val);
    vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_POPW: {
    if (vm->sp + 2 > STACK_MEM_SIZE) { vm->flags |= FLAG_HLT; return 1; }
    word val = (word)vm->stack_mem[vm->sp]
             | ((word)vm->stack_mem[vm->sp + 1] << 8);
    vm->sp += 2;
    dwrite_word(vm, instr.op1, val);
    vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_POPD: {
    if (vm->sp + 4 > STACK_MEM_SIZE) { vm->flags |= FLAG_HLT; return 1; }
    dword val = (dword)vm->stack_mem[vm->sp]
              | ((dword)vm->stack_mem[vm->sp + 1] << 8)
              | ((dword)vm->stack_mem[vm->sp + 2] << 16)
              | ((dword)vm->stack_mem[vm->sp + 3] << 24);
    vm->sp += 4;
    dwrite_dword(vm, instr.op1, val);
    vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_POPQ: {
    if (vm->sp + 8 > STACK_MEM_SIZE) { vm->flags |= FLAG_HLT; return 1; }
    qword val = (qword)vm->stack_mem[vm->sp]
              | ((qword)vm->stack_mem[vm->sp + 1] << 8)
              | ((qword)vm->stack_mem[vm->sp + 2] << 16)
              | ((qword)vm->stack_mem[vm->sp + 3] << 24)
              | ((qword)vm->stack_mem[vm->sp + 4] << 32)
              | ((qword)vm->stack_mem[vm->sp + 5] << 40)
              | ((qword)vm->stack_mem[vm->sp + 6] << 48)
              | ((qword)vm->stack_mem[vm->sp + 7] << 56);
    vm->sp += 8;
    dwrite_qword(vm, instr.op1, val);
    vm->ip = instr_next(vm->ip); return 0;
  }

  /* ── float arithmetic  (mem,mem) / (mem,imm) ──────────── */
  case OP_FADD: {
    dword _a = dread_dword(vm, instr.op1);
    dword _b = dread_dword(vm, instr.op2);
    float af, bf; memcpy(&af, &_a, 4); memcpy(&bf, &_b, 4);
    float rf = af + bf; dword _r; memcpy(&_r, &rf, 4);
    dwrite_dword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_FADDI: {
    dword _a = dread_dword(vm, instr.op1);
    float af; memcpy(&af, &_a, 4);
    float bf; memcpy(&bf, &instr.op2, 4);
    float rf = af + bf; dword _r; memcpy(&_r, &rf, 4);
    dwrite_dword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_FSUB: {
    dword _a = dread_dword(vm, instr.op1);
    dword _b = dread_dword(vm, instr.op2);
    float af, bf; memcpy(&af, &_a, 4); memcpy(&bf, &_b, 4);
    float rf = af - bf; dword _r; memcpy(&_r, &rf, 4);
    dwrite_dword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_FSUBI: {
    dword _a = dread_dword(vm, instr.op1);
    float af; memcpy(&af, &_a, 4);
    float bf; memcpy(&bf, &instr.op2, 4);
    float rf = af - bf; dword _r; memcpy(&_r, &rf, 4);
    dwrite_dword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_FMUL: {
    dword _a = dread_dword(vm, instr.op1);
    dword _b = dread_dword(vm, instr.op2);
    float af, bf; memcpy(&af, &_a, 4); memcpy(&bf, &_b, 4);
    float rf = af * bf; dword _r; memcpy(&_r, &rf, 4);
    dwrite_dword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_FMULI: {
    dword _a = dread_dword(vm, instr.op1);
    float af; memcpy(&af, &_a, 4);
    float bf; memcpy(&bf, &instr.op2, 4);
    float rf = af * bf; dword _r; memcpy(&_r, &rf, 4);
    dwrite_dword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_FDIV: {
    dword _a = dread_dword(vm, instr.op1);
    dword _b = dread_dword(vm, instr.op2);
    float af, bf; memcpy(&af, &_a, 4); memcpy(&bf, &_b, 4);
    float rf = af / bf; dword _r; memcpy(&_r, &rf, 4);
    dwrite_dword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_FDIVI: {
    dword _a = dread_dword(vm, instr.op1);
    float af; memcpy(&af, &_a, 4);
    float bf; memcpy(&bf, &instr.op2, 4);
    float rf = af / bf; dword _r; memcpy(&_r, &rf, 4);
    dwrite_dword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }

  /* ── double arithmetic  (mem,mem) / (mem,imm) ────────── */
  case OP_DFADD: {
    qword _a = dread_qword(vm, instr.op1);
    qword _b = dread_qword(vm, instr.op2);
    double ad, bd; memcpy(&ad, &_a, 8); memcpy(&bd, &_b, 8);
    double rd = ad + bd; qword _r; memcpy(&_r, &rd, 8);
    dwrite_qword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_DFADDI: {
    qword _a = dread_qword(vm, instr.op1);
    double ad; memcpy(&ad, &_a, 8);
    double bd; memcpy(&bd, &instr.op2, 8);
    double rd = ad + bd; qword _r; memcpy(&_r, &rd, 8);
    dwrite_qword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_DFSUB: {
    qword _a = dread_qword(vm, instr.op1);
    qword _b = dread_qword(vm, instr.op2);
    double ad, bd; memcpy(&ad, &_a, 8); memcpy(&bd, &_b, 8);
    double rd = ad - bd; qword _r; memcpy(&_r, &rd, 8);
    dwrite_qword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_DFSUBI: {
    qword _a = dread_qword(vm, instr.op1);
    double ad; memcpy(&ad, &_a, 8);
    double bd; memcpy(&bd, &instr.op2, 8);
    double rd = ad - bd; qword _r; memcpy(&_r, &rd, 8);
    dwrite_qword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_DFMUL: {
    qword _a = dread_qword(vm, instr.op1);
    qword _b = dread_qword(vm, instr.op2);
    double ad, bd; memcpy(&ad, &_a, 8); memcpy(&bd, &_b, 8);
    double rd = ad * bd; qword _r; memcpy(&_r, &rd, 8);
    dwrite_qword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_DFMULI: {
    qword _a = dread_qword(vm, instr.op1);
    double ad; memcpy(&ad, &_a, 8);
    double bd; memcpy(&bd, &instr.op2, 8);
    double rd = ad * bd; qword _r; memcpy(&_r, &rd, 8);
    dwrite_qword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_DFDIV: {
    qword _a = dread_qword(vm, instr.op1);
    qword _b = dread_qword(vm, instr.op2);
    double ad, bd; memcpy(&ad, &_a, 8); memcpy(&bd, &_b, 8);
    double rd = ad / bd; qword _r; memcpy(&_r, &rd, 8);
    dwrite_qword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }
  case OP_DFDIVI: {
    qword _a = dread_qword(vm, instr.op1);
    double ad; memcpy(&ad, &_a, 8);
    double bd; memcpy(&bd, &instr.op2, 8);
    double rd = ad / bd; qword _r; memcpy(&_r, &rd, 8);
    dwrite_qword(vm, instr.op1, _r); vm->ip = instr_next(vm->ip); return 0;
  }

  default:
    return -1;
  }
  return -1;
}
