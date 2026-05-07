#ifndef MEM_H
#define MEM_H

#include <core/vm.h>

void dwrite_byte(struct zzvm* vm, ptr offset, byte data);
void dwrite_word(struct zzvm* vm, ptr offset, word data);
void dwrite_dword(struct zzvm* vm, ptr offset, dword data);
void dwrite_qword(struct zzvm* vm, ptr offset, qword data);

byte dread_byte(struct zzvm* vm, ptr offset);
word dread_word(struct zzvm* vm, ptr offset);
dword dread_dword(struct zzvm* vm, ptr offset);
qword dread_qword(struct zzvm* vm, ptr offset);

#endif
