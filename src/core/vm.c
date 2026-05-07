#include <core/vm.h>
#include <vm.h>

#include <stdio.h>

int vm_init(struct zzvm* vm, ptr entry){
  vm->ip = entry;
  vm->sp = STACK_MEM_SIZE;
  return 0;
}

void vm_debug_code(struct zzvm* vm, ptr addr, int count){
  if (count == 0) count = 10;
  for(int i = 0; i < count; i++){
    printf("%x ", vm->code_mem[addr + (ptr)i]);
  }
}

void vm_debug_data(struct zzvm* vm, ptr addr, int count){
  if (count == 0) count = 10;
  for(int i = 0; i < count; i++){
    printf("%x ", vm->data_mem[addr + (ptr)i]);
  }
}

void vm_display(struct zzvm* vm){
  (void)vm;
}
