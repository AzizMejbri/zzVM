#include <core/mem.h>

#include <stdlib.h>

void dwrite_byte(struct zzvm *vm, ptr offset, byte data){
  vm->data_mem[offset] = data;
}
void dwrite_word(struct zzvm *vm, ptr offset, word data){
  vm->data_mem[offset] = (byte)(data & 0xff);
  vm->data_mem[offset+1] = (byte)((data >> 8) & 0xff);
}
void dwrite_dword(struct zzvm *vm, ptr offset, dword data){
  vm->data_mem[offset] = (byte)(data & 0xff);
  vm->data_mem[offset+1] = (byte)((data >> 8) & 0xff);
  vm->data_mem[offset+2] = (byte)((data >> 16) & 0xff);
  vm->data_mem[offset+3] = (byte)((data >> 24) & 0xff);
}
void dwrite_qword(struct zzvm *vm, ptr offset, qword data){
  vm->data_mem[offset] = (byte)(data & 0xff);
  vm->data_mem[offset+1] = (byte)((data >> 8) & 0xff);
  vm->data_mem[offset+2] = (byte)((data >> 16) & 0xff);
  vm->data_mem[offset+3] = (byte)((data >> 24) & 0xff);
  vm->data_mem[offset+4] = (byte)((data >> 32) & 0xff);
  vm->data_mem[offset+5] = (byte)((data >> 40) & 0xff);
  vm->data_mem[offset+6] = (byte)((data >> 48) & 0xff);
  vm->data_mem[offset+7] = (byte)((data >> 56) & 0xff);
}

byte dread_byte(struct zzvm* vm, ptr offset){
  return vm->data_mem[offset];
}
word dread_word(struct zzvm* vm, ptr offset){
  return (word)vm->data_mem[offset]
       | ((word)vm->data_mem[offset+1] << 8);
}
dword dread_dword(struct zzvm* vm, ptr offset){
  return (dword)vm->data_mem[offset]
       | ((dword)vm->data_mem[offset+1] << 8)
       | ((dword)vm->data_mem[offset+2] << 16)
       | ((dword)vm->data_mem[offset+3] << 24);
}
qword dread_qword(struct zzvm* vm, ptr offset){
  return (qword)vm->data_mem[offset]
       | ((qword)vm->data_mem[offset+1] << 8)
       | ((qword)vm->data_mem[offset+2] << 16)
       | ((qword)vm->data_mem[offset+3] << 24)
       | ((qword)vm->data_mem[offset+4] << 32)
       | ((qword)vm->data_mem[offset+5] << 40)
       | ((qword)vm->data_mem[offset+6] << 48)
       | ((qword)vm->data_mem[offset+7] << 56);
}
