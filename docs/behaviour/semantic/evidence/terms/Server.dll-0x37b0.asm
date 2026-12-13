0000 push ebp
0001 mov ebp, esp
0003 sub esp, 0x7f8
0009 push ebx
000a push esi
000b lea eax, [ebp - 0x7f8]
0011 push edi
0012 mov edi, dword ptr [ebp + 8]
0015 mov dword ptr [ebp - 4], eax
0018 cmp di, 0xfffe
001d je 0x37d6
001f cmp di, 0xffff
0024 jne 0x37f1
0026 lea eax, [ebp - 0x7f8]
002c cmp dword ptr [ebp - 4], eax
002f je 0x3a79
0035 sub dword ptr [ebp - 4], 2
0039 mov eax, dword ptr [ebp - 4]
003c mov di, word ptr [eax]
003f jmp 0x37c8
0041 mov ecx, dword ptr [0]
0047 mov ebx, dword ptr [0]
004d movzx eax, di
0050 fld dword ptr [8]
0056 mov ecx, dword ptr [ecx]
0058 lea eax, [eax + eax*2]
005b movzx esi, word ptr [ecx + eax*2]
005f lea edi, [ecx + eax*2]
0062 imul esi, esi, 0x34
0065 mov eax, dword ptr [ebx + 0xc]
0068 add esi, dword ptr [eax + 0x10]
006b mov ecx, dword ptr [esi + 8]
006e fmul dword ptr [ecx + 4]
0071 fld dword ptr [4]
0077 fmul dword ptr [ecx]
0079 faddp st(1)
007b fld dword ptr [0xc]
0081 fmul dword ptr [ecx + 8]
0084 faddp st(1)
0086 fsub dword ptr [ecx + 0xc]
0089 fcom dword ptr [0]
008f fnstsw ax
0091 sahf 
0092 jbe 0x384b
0094 fstp st(0)
0096 jmp 0x3a70
009b fld dword ptr [0]
00a1 fchs 
00a3 fld st(1)
00a5 fcompp 
00a7 fnstsw ax
00a9 sahf 
00aa fstp st(0)
00ac jae 0x3867
00ae mov di, word ptr [edi + 2]
00b2 jmp 0x37c8
00b7 mov edx, dword ptr [esi + 4]
00ba test edx, edx
00bc je 0x3a62
00c2 fld dword ptr [ecx + 4]
00c5 fcomp dword ptr [0]
00cb fnstsw ax
00cd sahf 
00ce jbe 0x3a62
00d4 mov eax, dword ptr [ebx + 0x38]
00d7 mov ebx, dword ptr [0]
00dd fld dword ptr [ebx + 0x28]
00e0 fadd dword ptr [eax + 0x7c]
00e3 fmul dword ptr [ecx + 8]
00e6 fld dword ptr [ebx + 0x20]
00e9 fadd dword ptr [eax + 0x74]
00ec fmul dword ptr [ecx]
00ee faddp st(1)
00f0 fld dword ptr [ebx + 0x24]
00f3 fadd dword ptr [eax + 0x78]
00f6 fmul dword ptr [ecx + 4]
00f9 fadd st(1)
00fb fcomp dword ptr [0]
0101 fnstsw ax
0103 sahf 
0104 fstp st(0)
0106 ja 0x3a62
010c push edx
010d call 0x38c2
0112 test eax, eax
0114 pop ecx
0115 je 0x3a62
011b mov eax, dword ptr [ebp + 0xc]
011e push 0x34
0120 pop ebx
0121 mov dword ptr [ebp + 8], 0x43fa0000
0128 inc dword ptr [eax + 0xc]
012b mov ecx, dword ptr [0]
0131 mov eax, dword ptr [esi + 8]
0134 mov ecx, dword ptr [ecx + 4]
0137 mov eax, dword ptr [eax]
0139 mov dword ptr [ecx], eax
013b mov ecx, dword ptr [0]
0141 mov eax, dword ptr [esi + 8]
0144 mov ecx, dword ptr [ecx + 4]
0147 mov eax, dword ptr [eax + 4]
014a mov dword ptr [ecx + 4], eax
014d mov ecx, dword ptr [0]
0153 mov eax, dword ptr [esi + 8]
0156 mov ecx, dword ptr [ecx + 4]
0159 mov eax, dword ptr [eax + 8]
015c mov dword ptr [ecx + 8], eax
015f mov ecx, dword ptr [0]
0165 mov eax, dword ptr [esi + 8]
0168 mov ecx, dword ptr [ecx + 4]
016b mov eax, dword ptr [eax + 0xc]
016e mov dword ptr [ecx + 0xc], eax
0171 mov eax, dword ptr [0]
0176 mov ecx, dword ptr [eax + 8]
0179 mov edx, dword ptr [eax + 0xc]
017c mov eax, dword ptr [eax + 4]
017f mov ecx, dword ptr [edx + ecx*4 + 0xd8]
0186 mov dword ptr [eax + 0x10], ecx
0189 mov ecx, dword ptr [esi + 0x14]
018c mov eax, esi
018e sub eax, dword ptr [ecx + 0x10]
0191 movzx ecx, word ptr [ecx + 0x12c]
0198 cdq 
0199 idiv ebx
019b shl ecx, 0x10
019e mov edx, 0x68
01a3 or eax, ecx
01a5 mov ecx, dword ptr [0]
01ab mov ecx, dword ptr [ecx + 4]
01ae mov dword ptr [ecx + 0x14], eax
01b1 mov ecx, dword ptr [esi + 8]
01b4 fld dword ptr [edx]
01b6 fmul dword ptr [ecx + 8]
01b9 fld dword ptr [edx - 4]
01bc fmul dword ptr [ecx + 4]
01bf faddp st(1)
01c1 fld dword ptr [edx - 8]
01c4 fmul dword ptr [ecx]
01c6 faddp st(1)
01c8 fsub dword ptr [ecx + 0xc]
01cb fcom dword ptr [ebp + 8]
01ce fnstsw ax
01d0 sahf 
01d1 jae 0x3988
01d3 fstp dword ptr [ebp + 8]
01d6 jmp 0x398a
01d8 fstp st(0)
01da add edx, 0xc
01dd cmp edx, 0x98
01e3 jl 0x3964
01e5 fld dword ptr [ebp + 8]
01e8 fcomp dword ptr [0]
01ee fnstsw ax
01f0 sahf 
01f1 jae 0x3a70
01f7 fld dword ptr [ecx + 4]
01fa fcomp dword ptr [0]
0200 fnstsw ax
0202 sahf 
0203 jbe 0x39d9
0205 mov eax, dword ptr [0]
020a push esi
020b mov ecx, dword ptr [eax + 8]
020e mov edx, dword ptr [eax + 0xc]
0211 push dword ptr [edx + ecx*4 + 0xd8]
0218 push dword ptr [eax + 0x38]
021b push dword ptr [ebp + 0xc]
021e push dword ptr [eax + 4]
0221 call 0x39d6
0226 add esp, 0x14
0229 fld dword ptr [ebp + 8]
022c mov eax, dword ptr [esi + 8]
022f fchs 
0231 fld st(0)
0233 fmul dword ptr [eax]
0235 fstp dword ptr [ebp - 0x10]
0238 fld dword ptr [eax + 4]
023b fmul st(1)
023d fstp dword ptr [ebp - 0xc]
0240 fmul dword ptr [eax + 8]
0243 fld dword ptr [ebp - 0x10]
0246 fadd dword ptr [0]
024c lea eax, [ebp - 0x1c]
024f push eax
0250 lea eax, [ebp - 0x28]
0253 push eax
0254 fstp dword ptr [0]
025a fld dword ptr [ebp - 0xc]
025d fadd dword ptr [4]
0263 fstp dword ptr [4]
0269 fld st(0)
026b fadd dword ptr [8]
0271 fstp dword ptr [8]
0277 fld dword ptr [ebp - 0x10]
027a fadd dword ptr [0xc]
0280 fstp dword ptr [0xc]
0286 fld dword ptr [ebp - 0xc]
0289 fadd dword ptr [0x10]
028f fstp dword ptr [0x10]
0295 fadd dword ptr [0x14]
029b fstp dword ptr [0x14]
02a1 call 0x3a56
02a6 mov eax, dword ptr [0]
02ab pop ecx
02ac pop ecx
02ad mov dword ptr [eax + 0x10], esi
02b0 jmp 0x3a70
02b2 mov ecx, dword ptr [ebp - 4]
02b5 mov ax, word ptr [edi + 2]
02b9 add dword ptr [ebp - 4], 2
02bd mov word ptr [ecx], ax
02c0 mov di, word ptr [edi + 4]
02c4 jmp 0x37c8
02c9 pop edi
02ca pop esi
02cb pop ebx
02cc leave 
02cd ret 