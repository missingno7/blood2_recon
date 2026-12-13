0000 push ebp
0001 mov ebp, esp
0003 sub esp, 0x850
0009 push ebx
000a push esi
000b push edi
000c push 0
000e lea ecx, [ebp - 0x1c]
0011 call 0x2efe
0016 lea eax, [ebp - 0x1c]
0019 mov dword ptr [ebp - 0x14], 0
0020 push eax
0021 call 0x2f0e
0026 fld dword ptr [0]
002c fadd dword ptr [0]
0032 fld dword ptr [4]
0038 fadd dword ptr [4]
003e lea eax, [ebp - 0x20]
0041 pop ecx
0042 mov ecx, dword ptr [0]
0048 mov dword ptr [ebp - 0x3c], eax
004b lea eax, [ebp - 0x20]
004e mov dword ptr [ebp - 0x7c], 0
0055 fstp dword ptr [ebp - 0xc]
0058 fld dword ptr [8]
005e fadd dword ptr [8]
0064 mov dword ptr [ebp - 0x4c], 0x60
006b mov dword ptr [ebp - 0x6c], eax
006e mov dword ptr [ebp - 0x78], 0
0075 mov dword ptr [ebp - 0x48], 0
007c mov edi, dword ptr [ebp + 8]
007f lea eax, [ebp - 0x850]
0085 fstp dword ptr [ebp - 8]
0088 mov dword ptr [ebp - 4], eax
008b fld st(0)
008d fsub dword ptr [ecx + 0x28]
0090 fstp dword ptr [ebp - 0x68]
0093 fld dword ptr [ebp - 0xc]
0096 fsub dword ptr [ecx + 0x2c]
0099 fstp dword ptr [ebp - 0x64]
009c fld dword ptr [ebp - 8]
009f fsub dword ptr [ecx + 0x30]
00a2 fstp dword ptr [ebp - 0x60]
00a5 fadd dword ptr [ecx + 0x28]
00a8 fstp dword ptr [ebp - 0x5c]
00ab fld dword ptr [ebp - 0xc]
00ae fadd dword ptr [ecx + 0x2c]
00b1 fstp dword ptr [ebp - 0x58]
00b4 fld dword ptr [ebp - 8]
00b7 fadd dword ptr [ecx + 0x30]
00ba fstp dword ptr [ebp - 0x54]
00bd fld dword ptr [0]
00c3 fadd dword ptr [0xc]
00c9 fld dword ptr [4]
00cf fadd dword ptr [0x10]
00d5 fstp dword ptr [ebp - 0xc]
00d8 fld dword ptr [8]
00de fadd dword ptr [0x14]
00e4 fstp dword ptr [ebp - 8]
00e7 fld st(0)
00e9 fsub dword ptr [ecx + 0x28]
00ec fstp dword ptr [ebp - 0x38]
00ef fld dword ptr [ebp - 0xc]
00f2 fsub dword ptr [ecx + 0x2c]
00f5 fstp dword ptr [ebp - 0x34]
00f8 fld dword ptr [ebp - 8]
00fb fsub dword ptr [ecx + 0x30]
00fe fstp dword ptr [ebp - 0x30]
0101 fadd dword ptr [ecx + 0x28]
0104 fstp dword ptr [ebp - 0x2c]
0107 fld dword ptr [ebp - 0xc]
010a fadd dword ptr [ecx + 0x2c]
010d fstp dword ptr [ebp - 0x28]
0110 fld dword ptr [ebp - 8]
0113 fadd dword ptr [ecx + 0x30]
0116 fstp dword ptr [ebp - 0x24]
0119 cmp di, 0xfffe
011e je 0x300f
0120 cmp di, 0xffff
0125 jne 0x302a
0127 lea eax, [ebp - 0x850]
012d cmp dword ptr [ebp - 4], eax
0130 je 0x331e
0136 sub dword ptr [ebp - 4], 2
013a mov eax, dword ptr [ebp - 4]
013d mov di, word ptr [eax]
0140 jmp 0x3001
0142 mov edx, dword ptr [0]
0148 inc dword ptr [0]
014e movzx eax, di
0151 mov edx, dword ptr [edx]
0153 lea eax, [eax + eax*2]
0156 movzx esi, word ptr [edx + eax*2]
015a lea edi, [edx + eax*2]
015d imul esi, esi, 0x34
0160 mov eax, dword ptr [ecx + 0xc]
0163 add esi, dword ptr [eax + 0x10]
0166 mov eax, dword ptr [esi + 8]
0169 fld dword ptr [eax + 4]
016c fmul dword ptr [8]
0172 fld dword ptr [eax + 8]
0175 fmul dword ptr [0xc]
017b faddp st(1)
017d fld dword ptr [4]
0183 fmul dword ptr [eax]
0185 fadd st(1)
0187 fsub dword ptr [eax + 0xc]
018a fstp st(1)
018c fcom dword ptr [0]
0192 fnstsw ax
0194 sahf 
0195 jbe 0x308a
0197 mov di, word ptr [edi + 4]
019b fstp st(0)
019d jmp 0x3001
01a2 fld dword ptr [0]
01a8 fchs 
01aa fld st(1)
01ac fcompp 
01ae fnstsw ax
01b0 sahf 
01b1 fstp st(0)
01b3 jae 0x30a6
01b5 mov di, word ptr [edi + 2]
01b9 jmp 0x3001
01be mov dword ptr [ebp - 0x20], 1
01c5 mov eax, dword ptr [esi + 8]
01c8 mov dword ptr [ebp - 0x50], eax
01cb mov dword ptr [ebp - 0x80], eax
01ce movzx eax, word ptr [esi + 0xc]
01d2 lea ecx, [ebp - 0x80]
01d5 push ecx
01d6 call dword ptr [eax*4]
01dd pop ecx
01de mov ebx, eax
01e0 movzx eax, word ptr [esi + 0xc]
01e4 lea ecx, [ebp - 0x50]
01e7 push ecx
01e8 call dword ptr [eax*4]
01ef cmp ebx, eax
01f1 pop ecx
01f2 jne 0x333c
01f8 cmp ebx, 2
01fb jne 0x3335
0201 push dword ptr [esi + 4]
0204 call 0x30f1
0209 test eax, eax
020b pop ecx
020c je 0x328f
0212 cmp dword ptr [ebp + 0x10], 0
0216 je 0x3205
021c fld dword ptr [0xc]
0222 fsub dword ptr [0]
0228 push ecx
0229 push ecx
022a fchs 
022c fst dword ptr [ebp - 0x10]
022f fld dword ptr [0x10]
0235 fsub dword ptr [4]
023b fchs 
023d fst dword ptr [ebp - 0xc]
0240 fld dword ptr [0x14]
0246 fsub dword ptr [8]
024c fchs 
024e fst dword ptr [ebp - 8]
0251 fld st(2)
0253 fmul st(3)
0255 fld st(2)
0257 fmul st(3)
0259 faddp st(1)
025b fld st(1)
025d fmul st(2)
025f faddp st(1)
0261 fstp qword ptr [esp]
0264 fstp st(0)
0266 fstp st(0)
0268 fstp st(0)
026a call 0x3157
026f fdivr dword ptr [0]
0275 mov eax, dword ptr [esi + 8]
0278 pop ecx
0279 pop ecx
027a mov ebx, dword ptr [ebp + 0xc]
027d push esi
027e fld st(0)
0280 fmul dword ptr [ebp - 0x10]
0283 fadd dword ptr [eax]
0285 fstp dword ptr [ebp - 0x10]
0288 fld st(0)
028a fmul dword ptr [ebp - 0xc]
028d fadd dword ptr [eax + 4]
0290 fstp dword ptr [ebp - 0xc]
0293 fmul dword ptr [ebp - 8]
0296 fadd dword ptr [eax + 8]
0299 mov eax, dword ptr [0]
029e mov ecx, dword ptr [eax + 8]
02a1 mov edx, dword ptr [eax + 0xc]
02a4 fstp dword ptr [ebp - 8]
02a7 push dword ptr [edx + ecx*4 + 0xd8]
02ae push dword ptr [eax + 0x38]
02b1 push ebx
02b2 push dword ptr [eax + 4]
02b5 call 0x31a2
02ba add esp, 0x14
02bd inc dword ptr [ebx + 0xc]
02c0 xor ebx, ebx
02c2 push dword ptr [esi + 4]
02c5 call 0x31b2
02ca test eax, eax
02cc pop ecx
02cd je 0x31f7
02cf fld dword ptr [ebp - 0x10]
02d2 fadd dword ptr [0xc]
02d8 fstp dword ptr [0xc]
02de fld dword ptr [ebp - 0xc]
02e1 fadd dword ptr [0x10]
02e7 fstp dword ptr [0x10]
02ed fld dword ptr [ebp - 8]
02f0 fadd dword ptr [0x14]
02f6 fstp dword ptr [0x14]
02fc call 0x31e9
0301 test eax, eax
0303 je 0x330b
0309 inc ebx
030a cmp ebx, 0x32
030d jb 0x31aa
030f cmp ebx, 0x32
0312 je 0x32ed
0318 jmp 0x328f
031d mov ecx, dword ptr [0]
0323 mov eax, dword ptr [esi + 8]
0326 push 0x34
0328 mov ecx, dword ptr [ecx + 4]
032b mov eax, dword ptr [eax]
032d pop ebx
032e mov dword ptr [ecx], eax
0330 mov ecx, dword ptr [0]
0336 mov eax, dword ptr [esi + 8]
0339 mov ecx, dword ptr [ecx + 4]
033c mov eax, dword ptr [eax + 4]
033f mov dword ptr [ecx + 4], eax
0342 mov ecx, dword ptr [0]
0348 mov eax, dword ptr [esi + 8]
034b mov ecx, dword ptr [ecx + 4]
034e mov eax, dword ptr [eax + 8]
0351 mov dword ptr [ecx + 8], eax
0354 mov ecx, dword ptr [0]
035a mov eax, dword ptr [esi + 8]
035d mov ecx, dword ptr [ecx + 4]
0360 mov eax, dword ptr [eax + 0xc]
0363 mov dword ptr [ecx + 0xc], eax
0366 mov eax, dword ptr [0]
036b mov ecx, dword ptr [eax + 8]
036e mov edx, dword ptr [eax + 0xc]
0371 mov eax, dword ptr [eax + 4]
0374 mov ecx, dword ptr [edx + ecx*4 + 0xd8]
037b mov dword ptr [eax + 0x10], ecx
037e mov ecx, dword ptr [esi + 0x14]
0381 mov eax, esi
0383 sub eax, dword ptr [ecx + 0x10]
0386 movzx ecx, word ptr [ecx + 0x12c]
038d cdq 
038e idiv ebx
0390 shl ecx, 0x10
0393 or eax, ecx
0395 mov ecx, dword ptr [0]
039b mov ecx, dword ptr [ecx + 4]
039e mov dword ptr [ecx + 0x14], eax
03a1 mov eax, dword ptr [ebp + 0xc]
03a4 inc dword ptr [eax + 0xc]
03a7 mov esi, dword ptr [esi + 8]
03aa fld dword ptr [esi + 8]
03ad fmul dword ptr [8]
03b3 fld dword ptr [esi + 4]
03b6 fmul dword ptr [4]
03bc faddp st(1)
03be fld dword ptr [0]
03c4 fmul dword ptr [esi]
03c6 fadd st(1)
03c8 fsub dword ptr [esi + 0xc]
03cb fcomp dword ptr [0]
03d1 fnstsw ax
03d3 sahf 
03d4 fstp st(0)
03d6 jbe 0x32c5
03d8 push 1
03da pop eax
03db jmp 0x32c7
03dd xor eax, eax
03df mov edx, dword ptr [ebp - 4]
03e2 xor ecx, ecx
03e4 test eax, eax
03e6 sete cl
03e9 add dword ptr [ebp - 4], 2
03ed mov cx, word ptr [edi + ecx*2 + 2]
03f2 mov di, word ptr [edi + eax*2 + 2]
03f7 mov word ptr [edx], cx
03fa mov ecx, dword ptr [0]
0400 jmp 0x3001
0405 mov eax, dword ptr [0]
040a mov dword ptr [0xc], eax
040f mov eax, dword ptr [4]
0414 mov dword ptr [0x10], eax
0419 mov eax, dword ptr [8]
041e mov dword ptr [0x14], eax
0423 lea eax, [ebp - 0x1c]
0426 push eax
0427 call 0x3314
042c pop ecx
042d mov ecx, dword ptr [ebp - 0x14]
0430 add dword ptr [ecx], eax
0432 xor eax, eax
0434 jmp 0x3330
0436 lea eax, [ebp - 0x1c]
0439 push eax
043a call 0x3327
043f pop ecx
0440 mov ecx, dword ptr [ebp - 0x14]
0443 push 1
0445 add dword ptr [ecx], eax
0447 pop eax
0448 pop edi
0449 pop esi
044a pop ebx
044b leave 
044c ret 
044d mov di, word ptr [edi + ebx*2 + 2]
0452 jmp 0x32e2
0454 cmp ebx, 1
0457 jne 0x328f
045d push dword ptr [esi + 4]
0460 call 0x334d
0465 test eax, eax
0467 pop ecx
0468 je 0x328f
046e lea eax, [ebp - 0x80]
0471 push eax
0472 push dword ptr [ebp + 0xc]
0475 push esi
0476 call 0x3363
047b add esp, 0xc
047e test eax, eax
0480 je 0x330b
0482 mov di, word ptr [edi + 4]
0486 jmp 0x32e2