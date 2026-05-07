#ifndef ZZVM_INSTRUCTION_H
#define ZZVM_INSTRUCTION_H

#include <vm.h>
#include <stddef.h>
#include <core/vm.h>

/*
 * Fixed-size instruction: 18 bytes total.
 * Stored raw in code_mem, fetched each cycle by the VM.
 *
 *   ┌──────────┬──────────────────┬──────────────────┐
 *   │ opcode   │      op1         │      op2         │
 *   │ 2 bytes  │   8 bytes        │   8 bytes        │
 *   └──────────┴──────────────────┴──────────────────┘
 *
 * The opcode alone determines what op1 and op2 mean:
 *   mem   — offset into vm->data_mem[]
 *   imm   — literal value
 *   cmem  — offset into vm->code_mem[]  (jumps)
 *
 * Encoding examples:
 *   add mem_a, mem_b:
 *     opcode=OP_ADD,  op1=a (data offset),  op2=b (data offset)
 *
 *   add mem_a, imm:
 *     opcode=OP_ADDI, op1=a (data offset),  op2=imm (literal)
 *
 *   jmp label:
 *     opcode=OP_JMP,  op1=label (code offset),  op2=0
 *
 *   hlt:
 *     opcode=OP_HLT,  op1=0, op2=0
 */
struct instruction {
  word  opcode;
  qword op1;
  qword op2;
};

/* read one instruction from code_mem at byte offset */
struct instruction instr_fetch(const struct zzvm *vm, ptr offset);

/* store one instruction into code_mem at byte offset */
void instr_store(struct zzvm *vm, ptr offset, struct instruction instr);

/* byte width of a single instruction (always 18) */
size_t instr_size(void);

/* advance past one instruction; returns next byte offset */
ptr instr_next(ptr offset);

/* execute the instruction at vm->ip; returns 0=ok, 1=halt, -1=error */
int instr_exec(struct zzvm *vm);

#endif
