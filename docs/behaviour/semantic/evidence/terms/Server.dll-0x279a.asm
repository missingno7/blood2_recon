0000 push ebp
0001 mov ebp, esp
0003 sub esp, 0x40
0006 push ebx
0007 push esi
0008 mov esi, dword ptr [ebp + 8]
000b push edi
000c mov edi, dword ptr [ebp + 0xc]
000f and dword ptr [ebp + 8], 0
0013 fld dword ptr [esi + 0x1c]
0016 lea ebx, [esi + 0x10]
0019 fstp dword ptr [edi]
001b mov eax, dword ptr [esi + 0x20]
001e mov dword ptr [edi + 4], eax
0021 mov eax, dword ptr [esi + 0x24]
0024 mov dword ptr [edi + 8], eax
0027 lea eax, [ebp - 0x2c]
002a push 0
002c push eax
002d and dword ptr [ebp - 4], 0
0031 lea eax, [ebp - 0x1c]
0034 push eax
0035 mov eax, dword ptr [esi + 0xc]
0038 push edi
0039 push ebx
003a push dword ptr [eax + 0x44]
003d call 0x27dc
0042 add esp, 0x18
0045 test eax, eax
0047 je 0x2917
004d fld dword ptr [ebp - 0x28]
0050 fmul dword ptr [edi + 4]
0053 fld dword ptr [ebp - 0x24]
0056 fmul dword ptr [edi + 8]
0059 faddp st(1)
005b fld dword ptr [ebp - 0x2c]
005e fmul dword ptr [edi]
0060 faddp st(1)
0062 fsub dword ptr [ebp - 0x20]
0065 fst dword ptr [ebp + 0xc]
0068 fcomp dword ptr [0]
006e fnstsw ax
0070 sahf 
0071 jae 0x2917
0077 lea eax, [ebp - 0x1c]
007a and dword ptr [ebp - 0x34], 0
007e mov dword ptr [ebp - 0x38], eax
0081 lea eax, [ebp - 0x40]
0084 push eax
0085 mov eax, dword ptr [esi + 0xc]
0088 mov dword ptr [ebp - 0x40], ebx
008b mov dword ptr [ebp - 0x3c], edi
008e push dword ptr [eax + 0x44]
0091 call 0x2830
0096 pop ecx
0097 test eax, eax
0099 pop ecx
009a je 0x2917
00a0 mov eax, dword ptr [ebp - 0x30]
00a3 mov dword ptr [ebp - 4], eax
00a6 push eax
00a7 mov eax, dword ptr [0]
00ac mov ecx, dword ptr [eax + 8]
00af mov edx, dword ptr [eax + 0xc]
00b2 push dword ptr [edx + ecx*4 + 0xd8]
00b9 push dword ptr [esi + 0x38]
00bc push edi
00bd push dword ptr [eax + 4]
00c0 call 0x285f
00c5 add esp, 0x14
00c8 cmp dword ptr [esi + 0x3c], 0
00cc je 0x289d
00ce fld dword ptr [0]
00d4 fsub dword ptr [ebp + 0xc]
00d7 mov eax, dword ptr [ebp - 4]
00da mov ecx, dword ptr [eax + 8]
00dd fld st(0)
00df fmul dword ptr [ecx]
00e1 fadd dword ptr [edi]
00e3 fstp dword ptr [edi]
00e5 mov ecx, dword ptr [eax + 8]
00e8 fld dword ptr [ecx + 4]
00eb fmul st(1)
00ed fadd dword ptr [edi + 4]
00f0 fstp dword ptr [edi + 4]
00f3 mov eax, dword ptr [eax + 8]
00f6 fld dword ptr [eax + 8]
00f9 fmul st(1)
00fb fadd dword ptr [edi + 8]
00fe fstp dword ptr [edi + 8]
0101 jmp 0x290b
0103 fld dword ptr [edi]
0105 fsub dword ptr [ebx]
0107 fld dword ptr [edi + 4]
010a fsub dword ptr [esi + 0x14]
010d mov eax, dword ptr [ebp - 4]
0110 mov eax, dword ptr [eax + 8]
0113 fstp dword ptr [ebp - 0xc]
0116 fld dword ptr [edi + 8]
0119 fsub dword ptr [esi + 0x18]
011c fld dword ptr [eax + 0xc]
011f fsub dword ptr [0]
0125 fld dword ptr [eax]
0127 fmul dword ptr [ebx]
0129 fld dword ptr [esi + 0x18]
012c fmul dword ptr [eax + 8]
012f faddp st(1)
0131 fld dword ptr [esi + 0x14]
0134 fmul dword ptr [eax + 4]
0137 faddp st(1)
0139 fsubp st(1)
013b fld st(2)
013d fmul dword ptr [eax]
013f fld st(2)
0141 fmul dword ptr [eax + 8]
0144 faddp st(1)
0146 fld dword ptr [ebp - 0xc]
0149 fmul dword ptr [eax + 4]
014c faddp st(1)
014e fdivp st(1)
0150 fld st(2)
0152 fmul st(1)
0154 fadd dword ptr [ebx]
0156 fstp dword ptr [edi]
0158 fld dword ptr [ebp - 0xc]
015b fmul st(1)
015d fadd dword ptr [esi + 0x14]
0160 fstp dword ptr [edi + 4]
0163 fld st(1)
0165 fmul st(1)
0167 fadd dword ptr [esi + 0x18]
016a fstp dword ptr [edi + 8]
016d fstp st(0)
016f fstp st(0)
0171 inc dword ptr [edi + 0xc]
0174 mov dword ptr [ebp - 4], 1
017b fstp st(0)
017d cmp dword ptr [ebp - 4], 0
0181 je 0x294a
0183 inc dword ptr [ebp + 8]
0186 cmp dword ptr [ebp + 8], 0x28
018a jl 0x27c1
0190 cmp dword ptr [0], 0
0197 jle 0x294a
0199 mov ecx, dword ptr [esi]
019b push dword ptr [esi + 0x38]
019e mov eax, dword ptr [ecx]
01a0 call dword ptr [eax + 0x2c]
01a3 push eax
01a4 push 0
01a9 call 0x2948
01ae pop ecx
01af pop ecx
01b0 pop edi
01b1 pop esi
01b2 pop ebx
01b3 leave 
01b4 ret 