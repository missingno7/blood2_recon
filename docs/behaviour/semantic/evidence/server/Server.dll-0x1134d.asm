0000 push ebp
0001 mov ebp, esp
0003 mov eax, 0x321c
0008 call 0x1135a
000d push ebx
000e push esi
000f push edi
0010 mov edi, dword ptr [ebp + 0xc]
0013 mov esi, dword ptr [ebp + 8]
0016 xor edx, edx
0018 mov eax, dword ptr [edi]
001a mov dword ptr [ebp - 0x1c], edx
001d mov dword ptr [ebp - 0x18], eax
0020 mov eax, dword ptr [edi + 4]
0023 mov dword ptr [ebp - 0x14], eax
0026 mov eax, dword ptr [edi + 8]
0029 mov dword ptr [ebp - 0x10], eax
002c mov eax, dword ptr [ebp + 0x10]
002f lea ebx, [ebp - 0x321c]
0035 mov ecx, dword ptr [eax]
0037 mov dword ptr [ebp - 0xc], ecx
003a mov ecx, dword ptr [eax + 4]
003d mov eax, dword ptr [eax + 8]
0040 mov dword ptr [ebp - 8], ecx
0043 mov dword ptr [ebp - 4], eax
0046 test byte ptr [esi], 1
0049 je 0x113d2
004b lea eax, [ebx + 8]
004e lea ecx, [ebp - 0x321c]
0054 cmp ebx, ecx
0056 je 0x114f3
005c sub eax, 0x20
005f lea edi, [ebp - 0x18]
0062 mov esi, eax
0064 sub ebx, 0x20
0067 movsd dword ptr es:[edi], dword ptr [esi]
0068 movsd dword ptr es:[edi], dword ptr [esi]
0069 movsd dword ptr es:[edi], dword ptr [esi]
006a lea esi, [eax + 0xc]
006d lea edi, [ebp - 0xc]
0070 movsd dword ptr es:[edi], dword ptr [esi]
0071 movsd dword ptr es:[edi], dword ptr [esi]
0072 mov ecx, dword ptr [eax - 4]
0075 movsd dword ptr es:[edi], dword ptr [esi]
0076 mov esi, dword ptr [ebx]
0078 mov dword ptr [ebp - 0x1c], ecx
007b test byte ptr [esi], 1
007e jne 0x1139b
0080 mov edi, dword ptr [ebp + 0xc]
0083 mov edx, ecx
0085 test byte ptr [esi], 2
0088 jne 0x114fa
008e cmp dword ptr [ebp + 0x1c], 0
0092 je 0x113e9
0094 push esi
0095 call dword ptr [ebp + 0x1c]
0098 mov edx, dword ptr [ebp - 0x1c]
009b pop ecx
009c mov eax, dword ptr [esi + 8]
009f fld dword ptr [ebp - 0x14]
00a2 fmul dword ptr [eax + 4]
00a5 fld dword ptr [ebp - 0x10]
00a8 fmul dword ptr [eax + 8]
00ab faddp st(1)
00ad fld dword ptr [ebp - 0x18]
00b0 fmul dword ptr [eax]
00b2 faddp st(1)
00b4 fsub dword ptr [eax + 0xc]
00b7 fld dword ptr [ebp - 0xc]
00ba fmul dword ptr [eax]
00bc fld dword ptr [ebp - 4]
00bf fmul dword ptr [eax + 8]
00c2 faddp st(1)
00c4 fld dword ptr [ebp - 8]
00c7 fmul dword ptr [eax + 4]
00ca faddp st(1)
00cc fsub dword ptr [eax + 0xc]
00cf fld st(1)
00d1 fcomp dword ptr [0]
00d7 fnstsw ax
00d9 sahf 
00da jbe 0x11440
00dc fcom dword ptr [0]
00e2 fnstsw ax
00e4 sahf 
00e5 jbe 0x11440
00e7 mov esi, dword ptr [esi + 0x30]
00ea fstp st(0)
00ec fstp st(0)
00ee jmp 0x11393
00f3 fld st(1)
00f5 fcomp dword ptr [0]
00fb fnstsw ax
00fd sahf 
00fe jae 0x11464
0100 fcom dword ptr [0]
0106 fnstsw ax
0108 sahf 
0109 jae 0x11464
010b mov esi, dword ptr [esi + 0x2c]
010e fstp st(0)
0110 fstp st(0)
0112 jmp 0x11393
0117 fld st(1)
0119 fcomp dword ptr [0]
011f fnstsw ax
0121 sahf 
0122 jbe 0x11476
0124 push 1
0126 pop eax
0127 jmp 0x11478
0129 xor eax, eax
012b fsub st(1)
012d xor ecx, ecx
012f mov dword ptr [ebx + 4], esi
0132 test eax, eax
0134 fdivr st(1)
0136 sete cl
0139 mov ecx, dword ptr [esi + ecx*4 + 0x2c]
013d mov esi, dword ptr [esi + eax*4 + 0x2c]
0141 mov dword ptr [ebx], ecx
0143 mov ecx, dword ptr [ebp - 0xc]
0146 mov dword ptr [ebx + 0x14], ecx
0149 mov ecx, dword ptr [ebp - 8]
014c mov dword ptr [ebx + 0x18], ecx
014f mov ecx, dword ptr [ebp - 4]
0152 mov dword ptr [ebx + 0x1c], ecx
0155 add ebx, 0x20
0158 fchs 
015a fstp dword ptr [ebp + 0x10]
015d fstp st(0)
015f fld dword ptr [ebp - 0xc]
0162 fsub dword ptr [ebp - 0x18]
0165 fmul dword ptr [ebp + 0x10]
0168 fadd dword ptr [ebp - 0x18]
016b fst dword ptr [ebx - 0x18]
016e fld dword ptr [ebp - 8]
0171 fsub dword ptr [ebp - 0x14]
0174 fmul dword ptr [ebp + 0x10]
0177 fadd dword ptr [ebp - 0x14]
017a fst dword ptr [ebp + 8]
017d fstp dword ptr [ebx - 0x14]
0180 fld dword ptr [ebp - 4]
0183 fsub dword ptr [ebp - 0x10]
0186 mov ecx, dword ptr [ebp + 8]
0189 mov dword ptr [ebp - 8], ecx
018c fmul dword ptr [ebp + 0x10]
018f fadd dword ptr [ebp - 0x10]
0192 fst dword ptr [ebp + 0x10]
0195 fstp dword ptr [ebx - 0x10]
0198 mov ecx, dword ptr [ebp + 0x10]
019b fstp dword ptr [ebp - 0xc]
019e mov dword ptr [ebp - 4], ecx
01a1 jmp 0x11393
01a6 xor eax, eax
01a8 jmp 0x11589
01ad test edx, edx
01af je 0x11587
01b5 mov eax, dword ptr [ebp + 0x14]
01b8 mov ecx, dword ptr [ebp - 0x14]
01bb fld dword ptr [ebp - 0x18]
01be mov dword ptr [eax + 4], ecx
01c1 mov ecx, dword ptr [ebp - 0x10]
01c4 fstp dword ptr [eax]
01c6 mov dword ptr [eax + 8], ecx
01c9 mov ecx, dword ptr [edx + 8]
01cc fld dword ptr [edi]
01ce fmul dword ptr [ecx]
01d0 fld dword ptr [ecx + 4]
01d3 fmul dword ptr [edi + 4]
01d6 faddp st(1)
01d8 fld dword ptr [ecx + 8]
01db fmul dword ptr [edi + 8]
01de faddp st(1)
01e0 fsub dword ptr [ecx + 0xc]
01e3 fcomp dword ptr [0]
01e9 fld dword ptr [ecx]
01eb fnstsw ax
01ed sahf 
01ee jbe 0x1155f
01f0 mov eax, dword ptr [ebp + 0x18]
01f3 fstp dword ptr [eax]
01f5 mov ecx, dword ptr [edx + 8]
01f8 mov ecx, dword ptr [ecx + 4]
01fb mov dword ptr [eax + 4], ecx
01fe mov ecx, dword ptr [edx + 8]
0201 mov ecx, dword ptr [ecx + 8]
0204 mov dword ptr [eax + 8], ecx
0207 mov ecx, dword ptr [edx + 8]
020a mov ecx, dword ptr [ecx + 0xc]
020d mov dword ptr [eax + 0xc], ecx
0210 jmp 0x11587
0212 mov eax, dword ptr [ebp + 0x18]
0215 fchs 
0217 fstp dword ptr [eax]
0219 mov ecx, dword ptr [edx + 8]
021c fld dword ptr [ecx + 4]
021f fchs 
0221 fstp dword ptr [eax + 4]
0224 mov ecx, dword ptr [edx + 8]
0227 fld dword ptr [ecx + 8]
022a fchs 
022c fstp dword ptr [eax + 8]
022f mov ecx, dword ptr [edx + 8]
0232 fld dword ptr [ecx + 0xc]
0235 fchs 
0237 fstp dword ptr [eax + 0xc]
023a mov eax, edx
023c pop edi
023d pop esi
023e pop ebx
023f leave 
0240 ret 