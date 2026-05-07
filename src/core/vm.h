#ifndef ZZVM_H
#define ZZVM_H

#include <vm.h>
#include <config.h>

struct zzvm {
  byte code_mem[CODE_MEM_SIZE];
  byte data_mem[DATA_MEM_SIZE];
  byte stack_mem[STACK_MEM_SIZE];
  qword ip;
  qword sp;
  qword flags;
};

int vm_init(struct zzvm* vm, ptr entry);
void vm_debug_code(struct zzvm* vm, ptr addr, int count);
void vm_debug_data(struct zzvm* vm, ptr addr, int count);
void vm_display(struct zzvm* vm);


#endif
