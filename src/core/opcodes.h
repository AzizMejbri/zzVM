#ifndef ZZVM_OPCODES_H
#define ZZVM_OPCODES_H

#include <vm.h>

/*
 * Every opcode encodes both the operation and the operand types.
 * Instruction format is fixed: 2-byte opcode + 8-byte op1 + 8-byte op2 = 18 bytes.
 *
 * Naming: [prefix][operation][suffix]
 *   prefix:  (none)=int,  f=float(32-bit),  df=double(64-bit)
 *   suffix:  (none)=byte, w=word,            d=dword,           q=qword
 *
 * Operand semantics depend on the opcode:
 *   mem   — offset into vm->data_mem[]
 *   imm   — literal value stored directly in the operand field
 *   cmem  — offset into vm->code_mem[]  (jumps only)
 */

enum {
  /* ── control ─────────────────────────────────────────────── */
  OP_NOP          = 0x0000,
  OP_HLT          = 0x0001,

  /* ── move  (mem, mem) ────────────────────────────────────── */
  OP_MOV          = 0x0002,
  OP_MOVW         = 0x0003,
  OP_MOVD         = 0x0004,
  OP_MOVQ         = 0x0005,

  /* ── write  (mem, imm) ───────────────────────────────────── */
  OP_WRITE        = 0x0006,
  OP_WRITEW       = 0x0007,
  OP_WRITED       = 0x0008,
  OP_WRITEQ       = 0x0009,

  /* ── print  (mem) ────────────────────────────────────────── */
  OP_PRINT        = 0x000A,
  OP_PRINTW       = 0x000B,
  OP_PRINTD       = 0x000C,
  OP_PRINTQ       = 0x000D,

  /* ── jumps  (cmem) ───────────────────────────────────────── */
  OP_JMP          = 0x000E,
  OP_JZ           = 0x000F,
  OP_JNZ          = 0x0010,
  OP_JE           = 0x0011,
  OP_JNE          = 0x0012,
  OP_JB           = 0x0013,
  OP_JNB          = 0x0014,
  OP_JA           = 0x0015,
  OP_JNA          = 0x0016,

  /* ── integer arithmetic  (mem,mem) / (mem,imm) ───────────── */
  OP_ADD          = 0x0017,
  OP_ADDI         = 0x0018,
  OP_ADDW         = 0x0019,
  OP_ADDWI        = 0x001A,
  OP_ADDD         = 0x001B,
  OP_ADDDI        = 0x001C,
  OP_ADDQ         = 0x001D,
  OP_ADDQI        = 0x001E,

  OP_SUB          = 0x001F,
  OP_SUBI         = 0x0020,
  OP_SUBW         = 0x0021,
  OP_SUBWI        = 0x0022,
  OP_SUBD         = 0x0023,
  OP_SUBDI        = 0x0024,
  OP_SUBQ         = 0x0025,
  OP_SUBQI        = 0x0026,

  OP_MUL          = 0x0027,
  OP_MULI         = 0x0028,
  OP_MULW         = 0x0029,
  OP_MULWI        = 0x002A,
  OP_MULD         = 0x002B,
  OP_MULDI        = 0x002C,
  OP_MULQ         = 0x002D,
  OP_MULQI        = 0x002E,

  OP_DIV          = 0x002F,
  OP_DIVI         = 0x0030,
  OP_DIVW         = 0x0031,
  OP_DIVWI        = 0x0032,
  OP_DIVD         = 0x0033,
  OP_DIVDI        = 0x0034,
  OP_DIVQ         = 0x0035,
  OP_DIVQI        = 0x0036,

  OP_MOD          = 0x0037,
  OP_MODI         = 0x0038,
  OP_MODW         = 0x0039,
  OP_MODWI        = 0x003A,
  OP_MODD         = 0x003B,
  OP_MODDI        = 0x003C,
  OP_MODQ         = 0x003D,
  OP_MODQI        = 0x003E,

  /* ── integer bitwise  (mem,mem) / (mem,imm) ──────────────── */
  OP_AND          = 0x003F,
  OP_ANDI         = 0x0040,
  OP_ANDW         = 0x0041,
  OP_ANDWI        = 0x0042,
  OP_ANDD         = 0x0043,
  OP_ANDDI        = 0x0044,
  OP_ANDQ         = 0x0045,
  OP_ANDQI        = 0x0046,

  OP_OR           = 0x0047,
  OP_ORI          = 0x0048,
  OP_ORW          = 0x0049,
  OP_ORWI         = 0x004A,
  OP_ORD          = 0x004B,
  OP_ORDI         = 0x004C,
  OP_ORQ          = 0x004D,
  OP_ORQI         = 0x004E,

  OP_XOR          = 0x004F,
  OP_XORI         = 0x0050,
  OP_XORW         = 0x0051,
  OP_XORWI        = 0x0052,
  OP_XORD         = 0x0053,
  OP_XORDI        = 0x0054,
  OP_XORQ         = 0x0055,
  OP_XORQI        = 0x0056,

  OP_SHL          = 0x0057,
  OP_SHLI         = 0x0058,
  OP_SHLW         = 0x0059,
  OP_SHLWI        = 0x005A,
  OP_SHLD         = 0x005B,
  OP_SHLDI        = 0x005C,
  OP_SHLQ         = 0x005D,
  OP_SHLQI        = 0x005E,

  OP_SHR          = 0x005F,
  OP_SHRI         = 0x0060,
  OP_SHRW         = 0x0061,
  OP_SHRWI        = 0x0062,
  OP_SHRD         = 0x0063,
  OP_SHRDI        = 0x0064,
  OP_SHRQ         = 0x0065,
  OP_SHRQI        = 0x0066,

  /* ── integer compare  (mem,mem) / (mem,imm) ──────────────── */
  OP_CMP          = 0x0067,
  OP_CMPI         = 0x0068,
  OP_CMPW         = 0x0069,
  OP_CMPWI        = 0x006A,
  OP_CMPD         = 0x006B,
  OP_CMPDI        = 0x006C,
  OP_CMPQ         = 0x006D,
  OP_CMPQI        = 0x006E,

  OP_TEST         = 0x006F,
  OP_TESTI        = 0x0070,
  OP_TESTW        = 0x0071,
  OP_TESTWI       = 0x0072,
  OP_TESTD        = 0x0073,
  OP_TESTDI       = 0x0074,
  OP_TESTQ        = 0x0075,
  OP_TESTQI       = 0x0076,

  /* ── float arithmetic  (mem,mem) / (mem,imm) ─────────────── */
  OP_FADD         = 0x0077,
  OP_FADDI        = 0x0078,
  OP_FSUB         = 0x0079,
  OP_FSUBI        = 0x007A,
  OP_FMUL         = 0x007B,
  OP_FMULI        = 0x007C,
  OP_FDIV         = 0x007D,
  OP_FDIVI        = 0x007E,

  /* ── double arithmetic  (mem,mem) / (mem,imm) ────────────── */
  OP_DFADD        = 0x007F,
  OP_DFADDI       = 0x0080,
  OP_DFSUB        = 0x0081,
  OP_DFSUBI       = 0x0082,
  OP_DFMUL        = 0x0083,
  OP_DFMULI       = 0x0084,
  OP_DFDIV        = 0x0085,
  OP_DFDIVI       = 0x0086,

  /* ── stack push  (mem, mem) / (mem, imm) ──────────────────── */
  OP_PUSH         = 0x0088,
  OP_PUSHI        = 0x0089,
  OP_PUSHW        = 0x008A,
  OP_PUSHWI       = 0x008B,
  OP_PUSHD        = 0x008C,
  OP_PUSHDI       = 0x008D,
  OP_PUSHQ        = 0x008E,
  OP_PUSHQI       = 0x008F,

  /* ── stack pop  (mem) ─────────────────────────────────────── */
  OP_POP          = 0x0090,
  OP_POPW         = 0x0091,
  OP_POPD         = 0x0092,
  OP_POPQ         = 0x0093,

  OP_COUNT,
};

/* human-readable name for an opcode */
const char *opcode_name(word opcode);

#endif
