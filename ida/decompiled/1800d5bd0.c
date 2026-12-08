char sub_1800D5BD0()
{
  __int64 **v0; // r14
  size_t v1; // rax
  __int64 *v2; // rdi
  __int64 v3; // rsi
  __int64 v4; // rbx
  __int64 v5; // rax
  bool v6; // zf
  struct ID3D10BlobVtbl *lpVtbl; // rax
  __int64 *v9; // rdi
  __int64 v10; // rsi
  __int64 v11; // rbx
  __int64 v12; // rax
  size_t v13; // rax
  __int64 *v14; // rdi
  __int64 v15; // rsi
  __int64 v16; // rbx
  __int64 v17; // rax
  CHAR pTarget[16]; // [rsp+60h] [rbp-A0h] BYREF
  CHAR v19[16]; // [rsp+70h] [rbp-90h] BYREF
  CHAR pEntrypoint[16]; // [rsp+80h] [rbp-80h] BYREF
  __m128 v21; // [rsp+90h] [rbp-70h]
  ID3DBlob *v22; // [rsp+A0h] [rbp-60h] BYREF
  ID3DBlob *ppCode; // [rsp+A8h] [rbp-58h] BYREF
  _DWORD v24[6]; // [rsp+B0h] [rbp-50h] BYREF
  int v25; // [rsp+C8h] [rbp-38h]
  __m128i v26[2]; // [rsp+CCh] [rbp-34h] BYREF
  _DWORD v27[4]; // [rsp+F0h] [rbp-10h] BYREF
  __m128i v28; // [rsp+100h] [rbp+0h]
  int v29; // [rsp+110h] [rbp+10h]
  char v30; // [rsp+114h] [rbp+14h]
  _BYTE v31[227]; // [rsp+115h] [rbp+15h] BYREF

  if ( hData != nullptr )
    v0 = *((__int64 ***)hData + 22);
  else
    v0 = nullptr;
  if ( *v0 == nullptr )
    return 0;
  if ( v0[9] != nullptr )
    sub_1800D6090();
  *(_QWORD *)pTarget = 0xE52BA5C89D0FC40FuLL;
  *(_QWORD *)&pTarget[8] = 0x9B6B306643BC55C6uLL;
  *(_QWORD *)v19 = 0xE52B9597A950B779uLL;
  *(_QWORD *)&v19[8] = 0x9B6B306643BC55C6uLL;
  *(__m128 *)pTarget = _mm_xor_ps(*(__m128 *)pTarget, *(__m128 *)v19);
  *(_QWORD *)pEntrypoint = 0xE52B9597C739D614uLL;
  *(_QWORD *)&pEntrypoint[8] = 0x9B6B306643BC55C6uLL;
  *(_QWORD *)v19 = 0xE52B9597A950B779uLL;
  v22 = (ID3DBlob *)0x9B6B306643BC55C6LL;
  *(_QWORD *)&v19[8] = 0x9B6B306643BC55C6uLL;
  *(__m128 *)pEntrypoint = _mm_xor_ps(*(__m128 *)pEntrypoint, *(__m128 *)v19);
  v1 = strlen((const char *)pSrcData);
  if ( D3DCompile(pSrcData, v1, nullptr, nullptr, nullptr, pEntrypoint, pTarget, 0, 0, &ppCode, nullptr) < 0 )
    return 0;
  v2 = *v0;
  v3 = **v0;
  v4 = ((__int64 (__fastcall *)(ID3DBlob *))ppCode->lpVtbl->GetBufferSize)(ppCode);
  v5 = ((__int64 (__fastcall *)(ID3DBlob *))ppCode->lpVtbl->GetBufferPointer)(ppCode);
  v6 = (*(unsigned int (__fastcall **)(__int64 *, __int64, __int64, _QWORD, __int64 **))(v3 + 96))(
         v2,
         v5,
         v4,
         0,
         v0 + 5) == 0;
  lpVtbl = ppCode->lpVtbl;
  if ( v6 )
  {
    v9 = *v0;
    v10 = **v0;
    v11 = ((__int64 (*)(void))lpVtbl->GetBufferSize)();
    v12 = ((__int64 (__fastcall *)(ID3DBlob *))ppCode->lpVtbl->GetBufferPointer)(ppCode);
    v6 = (*(unsigned int (__fastcall **)(__int64 *, __int64 *, __int64, __int64, __int64, __int64 **))(v10 + 88))(
           v9,
           &qword_1804F54C0,
           3,
           v12,
           v11,
           v0 + 6) == 0;
    lpVtbl = ppCode->lpVtbl;
    if ( v6 )
    {
      ((void (*)(void))lpVtbl->Release)();
      *(_QWORD *)v24 = 0x200000040LL;
      v24[2] = 4;
      *(_QWORD *)&v24[3] = 0x10000;
      (*(void (__fastcall **)(__int64 *, _DWORD *, _QWORD, __int64 **))(**v0 + 24))(*v0, v24, 0, v0 + 7);
      *(_QWORD *)pEntrypoint = 0xE52BA5C89D0FC409uLL;
      *(_QWORD *)&pEntrypoint[8] = 0x9B6B306643BC55C6uLL;
      *(_QWORD *)v19 = 0xE52B9597A950B779uLL;
      *(_QWORD *)&v19[8] = 0x9B6B306643BC55C6uLL;
      *(__m128 *)pEntrypoint = _mm_xor_ps(*(__m128 *)pEntrypoint, *(__m128 *)v19);
      *(_QWORD *)v19 = 0xE52B9597C739D614uLL;
      *(_QWORD *)&v19[8] = 0x9B6B306643BC55C6uLL;
      v21.m128_u64[0] = 0xE52B9597A950B779uLL;
      *(_QWORD *)pTarget = 0x9B6B306643BC55C6uLL;
      v21.m128_u64[1] = 0x9B6B306643BC55C6uLL;
      *(__m128 *)v19 = _mm_xor_ps(*(__m128 *)v19, v21);
      v13 = strlen((const char *)Str);
      if ( D3DCompile(Str, v13, nullptr, nullptr, nullptr, v19, pEntrypoint, 0, 0, &v22, nullptr) < 0 )
        return 0;
      v14 = *v0;
      v15 = **v0;
      v16 = ((__int64 (__fastcall *)(ID3DBlob *))v22->lpVtbl->GetBufferSize)(v22);
      v17 = ((__int64 (__fastcall *)(ID3DBlob *))v22->lpVtbl->GetBufferPointer)(v22);
      v6 = (*(unsigned int (__fastcall **)(__int64 *, __int64, __int64, _QWORD, __int64 **))(v15 + 120))(
             v14,
             v17,
             v16,
             0,
             v0 + 8) == 0;
      lpVtbl = v22->lpVtbl;
      if ( v6 )
      {
        ((void (*)(void))lpVtbl->Release)();
        v27[1] = 0;
        memset(v31, 0, sizeof(v31));
        v27[0] = 0;
        v27[2] = 1;
        v27[3] = 5;
        v28 = (__m128i)xmmword_180493C80;
        v29 = 1;
        v30 = 15;
        (*(void (__fastcall **)(__int64 *, _DWORD *, __int64 **))(**v0 + 160))(*v0, v27, v0 + 12);
        *(__m128i *)&v24[2] = 0;
        *(__int64 *)((char *)v26[0].m128i_i64 + 4) = 0;
        *(_QWORD *)v24 = 0x100000003LL;
        v26[0].m128i_i32[0] = 1;
        v25 = 1;
        (*(void (__fastcall **)(__int64 *, _DWORD *, __int64 **))(**v0 + 176))(*v0, v24, v0 + 11);
        v24[4] = 0;
        *(__int128 *)v24 = xmmword_180493B90;
        v26[0].m128i_i32[0] = 1;
        v25 = 1;
        v24[5] = 1;
        *(__int128 *)((char *)v26 + 4) = xmmword_180493BD0;
        v26[1].m128i_i32[1] = 8;
        (*(void (__fastcall **)(__int64 *, _DWORD *, __int64 **))(**v0 + 168))(*v0, v24, v0 + 13);
        *(_QWORD *)&v24[4] = 0;
        memset(v26, 0, 24);
        *(__int128 *)v24 = xmmword_180493C30;
        v25 = 8;
        (*(void (__fastcall **)(__int64 *, _DWORD *, __int64 **))(**v0 + 184))(*v0, v24, v0 + 9);
        sub_1800D5A20();
        return 1;
      }
    }
  }
  ((void (*)(void))lpVtbl->Release)();
  return 0;
}
