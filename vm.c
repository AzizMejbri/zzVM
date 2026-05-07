#include <core/vm.h>
#include <core/mem.h>

#include <stdio.h>

int main(void){
  struct zzvm vm = {0};
  vm_init(&vm, 0);
  vm_debug_code(&vm, 0, 10);
  dwrite_byte(&vm, 0, 100);
  vm_debug_data(&vm, 0, 10);
  int x = dread_byte(&vm, 0);
  printf("\nx = %x", x);
  return 0;
}
