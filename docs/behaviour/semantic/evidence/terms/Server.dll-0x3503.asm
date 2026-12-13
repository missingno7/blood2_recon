0000 push ebp
0001 mov ebp, esp
0003 sub esp, 0x7c
0006 fld dword ptr [0]
000c fadd dword ptr [0xc]
0012 mov eax, dword ptr [0]
0017 push ebx
0018 mov ebx, dword ptr [0]
001e push esi
001f fstp dword ptr [ebp - 0x1c]
0022 fld dword ptr [4]
0028 fadd dword ptr [0x10]
002e xor esi, esi
0030 push edi
0031 cmp ebx, esi
0033 fstp dword ptr [ebp - 0x18]
0036 fld dword ptr [8]
003c fadd dword ptr [0x14]
0042 fstp dword ptr [ebp - 0x14]
0045 fld dword ptr [ebp - 0x1c]
0048 fadd dword ptr [eax + 0x28]
004b fst dword ptr [ebp - 0x7c]
004e fld dword ptr [ebp - 0x18]
0051 fadd dword ptr [eax + 0x2c]
0054 fst dword ptr [ebp - 0x78]
0057 fld dword ptr [ebp - 0x14]
005a fadd dword ptr [eax + 0x30]
005d fst dword ptr [ebp - 0xc]
0060 fst dword ptr [ebp - 0x74]
0063 fld dword ptr [ebp - 0x1c]
0066 fsub dword ptr [eax + 0x28]
0069 fst dword ptr [ebp - 4]
006c fstp dword ptr [ebp - 0x70]
006f fld st(1)
0071 mov ecx, dword ptr [ebp - 4]
0074 mov dword ptr [ebp - 4], esi
0077 fstp dword ptr [ebp - 0x6c]
007a mov dword ptr [ebp - 0x64], ecx
007d fstp dword ptr [ebp - 0x68]
0080 fst dword ptr [ebp - 0x60]
0083 fld dword ptr [ebp - 0x14]
0086 fsub dword ptr [eax + 0x30]
0089 fst dword ptr [ebp - 8]
008c fstp dword ptr [ebp - 0x5c]
008f fld st(1)
0091 fstp dword ptr [ebp - 0x58]
0094 fstp dword ptr [ebp - 0x54]
0097 fld dword ptr [ebp - 8]
009a fst dword ptr [ebp - 0x50]
009d fld st(1)
009f fstp dword ptr [ebp - 0x4c]
00a2 fld dword ptr [ebp - 0x18]
00a5 fsub dword ptr [eax + 0x2c]
00a8 mov eax, ecx
00aa mov dword ptr [ebp - 0x40], eax
00ad mov dword ptr [ebp - 0x34], eax
00b0 fst dword ptr [ebp - 0x10]
00b3 fst dword ptr [ebp - 0x48]
00b6 fld dword ptr [ebp - 0xc]
00b9 mov eax, dword ptr [ebp - 0x10]
00bc fst dword ptr [ebp - 0x44]
00bf fld st(1)
00c1 mov dword ptr [ebp - 0x24], eax
00c4 mov eax, dword ptr [ebp - 8]
00c7 fstp dword ptr [ebp - 0x3c]
00ca mov dword ptr [ebp - 0x20], eax
00cd fstp dword ptr [ebp - 0x38]
00d0 fstp dword ptr [ebp - 0x30]
00d3 fstp dword ptr [ebp - 0x2c]
00d6 fstp dword ptr [ebp - 0x28]
00d9 jle 0x36b6
00df cmp dword ptr [ebp - 4], 0xa
00e3 jge 0x36b6
00e9 fld dword ptr [0]
00ef lea eax, [esi + esi*4]
00f2 push 8
00f4 lea edx, [ebp - 0x74]
00f7 pop edi
00f8 lea ecx, [eax*4]
00ff fld dword ptr [edx - 8]
0102 fmul dword ptr [ecx]
0104 fld dword ptr [edx]
0106 fmul dword ptr [ecx + 8]
0109 faddp st(1)
010b fld dword ptr [edx - 4]
010e fmul dword ptr [ecx + 4]
0111 faddp st(1)
0113 fsub dword ptr [ecx + 0xc]
0116 fst dword ptr [ebp - 0x10]
0119 fcomp st(1)
011b fnstsw ax
011d sahf 
011e jae 0x3628
0120 fstp st(0)
0122 fld dword ptr [ebp - 0x10]
0125 add edx, 0xc
0128 dec edi
0129 jne 0x3602
012b fcom dword ptr [0]
0131 fnstsw ax
0133 sahf 
0134 jae 0x36ab
0136 fsubr dword ptr [0]
013c fld dword ptr [ecx]
013e fmul st(1)
0140 push 8
0142 lea eax, [ebp - 0x74]
0145 fstp dword ptr [ebp - 0x1c]
0148 fld st(0)
014a fmul dword ptr [ecx + 4]
014d fstp dword ptr [ebp - 0x18]
0150 fmul dword ptr [ecx + 8]
0153 fld dword ptr [ebp - 0x1c]
0156 fadd dword ptr [0xc]
015c pop ecx
015d fstp dword ptr [0xc]
0163 fld dword ptr [ebp - 0x18]
0166 fadd dword ptr [0x10]
016c fstp dword ptr [0x10]
0172 fld st(0)
0174 fadd dword ptr [0x14]
017a fstp dword ptr [0x14]
0180 fld dword ptr [ebp - 0x1c]
0183 fadd dword ptr [eax - 8]
0186 fstp dword ptr [eax - 8]
0189 fld dword ptr [ebp - 0x18]
018c fadd dword ptr [eax - 4]
018f fstp dword ptr [eax - 4]
0192 fld st(0)
0194 fadd dword ptr [eax]
0196 fstp dword ptr [eax]
0198 add eax, 0xc
019b dec ecx
019c jne 0x3683
019e or esi, 0xffffffff
01a1 inc dword ptr [ebp - 4]
01a4 fstp st(0)
01a6 jmp 0x36ad
01a8 fstp st(0)
01aa inc esi
01ab cmp esi, ebx
01ad jl 0x35e2
01b3 pop edi
01b4 pop esi
01b5 pop ebx
01b6 leave 
01b7 ret 