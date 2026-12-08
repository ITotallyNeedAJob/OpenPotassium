__int64 __fastcall sub_18025D4C0(__int64 a1)
{
  unsigned __int64 v2; // rcx
  const char *v3; // rax
  unsigned __int64 v4; // rax
  int v5; // ecx
  unsigned __int64 *v6; // rsi
  unsigned __int64 v7; // rsi
  __int32 v8; // r14d
  __int64 v9; // rdx
  _QWORD *v10; // rcx
  _QWORD *v11; // rcx
  __int64 v12; // rdi
  __int64 v13; // rbx
  __int64 v14; // rax
  __int64 v15; // rdi
  __int64 v16; // rbx
  __int64 v17; // rax
  __int64 *v18; // rdi
  __int64 v19; // rax
  _QWORD *v20; // r12
  __int64 v21; // rcx
  _QWORD *v22; // r13
  __int64 v23; // rcx
  _QWORD *v24; // r15
  __int64 v25; // rcx
  __int64 v26; // rcx
  SIZE_T v27; // rbx
  const void *v28; // rax
  __int64 v29; // rdx
  __int64 v30; // rbx
  unsigned __int32 v31; // r13d
  int (__fastcall ***v32)(_QWORD, char **); // rax
  int (__fastcall ***v33)(_QWORD, char **); // rbx
  void (__fastcall ***v34)(_QWORD, __m128 *); // rax
  int v35; // edi
  int v36; // esi
  __int32 v37; // r14d
  __int32 v38; // r15d
  __int32 v39; // r12d
  size_t v40; // rax
  _DWORD *v41; // rcx
  __int64 v42; // rcx
  __int64 v43; // rax
  __m128 *v45; // rax
  __int64 v46; // rax
  __m128 *v47; // rax
  __int64 v48; // rax
  _BYTE v49[16]; // [rsp+60h] [rbp-A0h] BYREF
  char Str2[16]; // [rsp+70h] [rbp-90h] BYREF
  CHAR pEntrypoint[16]; // [rsp+80h] [rbp-80h] BYREF
  __m128 v52; // [rsp+90h] [rbp-70h]
  __m128 v53; // [rsp+A0h] [rbp-60h] BYREF
  __m128 v54; // [rsp+B0h] [rbp-50h]
  unsigned __int64 v55; // [rsp+C0h] [rbp-40h] BYREF
  ID3DBlob *ppErrorMsgs; // [rsp+C8h] [rbp-38h] BYREF
  ID3DBlob *v57; // [rsp+D0h] [rbp-30h] BYREF
  ID3DBlob *ppCode; // [rsp+D8h] [rbp-28h] BYREF
  __m128 v59; // [rsp+E0h] [rbp-20h] BYREF
  void *ppReflector; // [rsp+F0h] [rbp-10h] BYREF
  __m128 v61; // [rsp+100h] [rbp+0h] BYREF
  __m128 v62; // [rsp+110h] [rbp+10h]
  __m128 v63; // [rsp+120h] [rbp+20h] BYREF
  __m128 v64; // [rsp+130h] [rbp+30h]
  __m128 v65; // [rsp+140h] [rbp+40h]
  __m128 v66; // [rsp+150h] [rbp+50h] BYREF
  __m256i v67; // [rsp+160h] [rbp+60h] BYREF
  __int128 v68; // [rsp+180h] [rbp+80h] BYREF
  __int64 v69; // [rsp+190h] [rbp+90h]
  __int64 v70; // [rsp+198h] [rbp+98h]
  _QWORD v71[6]; // [rsp+1A0h] [rbp+A0h] BYREF
  char *Str[2]; // [rsp+1D0h] [rbp+D0h] BYREF
  _DWORD v73[8]; // [rsp+1E0h] [rbp+E0h] BYREF
  int v74; // [rsp+200h] [rbp+100h]
  _DWORD v75[4]; // [rsp+208h] [rbp+108h] BYREF
  __int64 v76; // [rsp+218h] [rbp+118h]
  _DWORD v77[40]; // [rsp+220h] [rbp+120h] BYREF

  v2 = *(_QWORD *)(a1 + 88);
  if ( v2 >= *(_QWORD *)(a1 + 96) )
    v2 = qword_1804F44E0;
  if ( v2 == qword_1804F44E0 || *(_DWORD *)(v2 + 12) != 8 )
    sub_180196B70(a1, 1, 8);
  *(_QWORD *)Str2 = 0x19D5CAD96B5CFA4FLL;
  *(_QWORD *)&Str2[8] = 0xC19569CD306DA5FEuLL;
  v52.m128_u64[0] = 0x56B2A4B01C3D880BLL;
  v55 = 0xC19569B95308CF9CuLL;
  v52.m128_u64[1] = 0xC19569B95308CF9CuLL;
  *(__m128 *)Str2 = _mm_xor_ps(*(__m128 *)Str2, v52);
  v3 = (const char *)sub_1801980B0(a1, 1);
  if ( strcmp(v3, Str2) != 0 )
  {
    *(_QWORD *)Str2 = 0x19D5CAD96B5CFA4FLL;
    *(_QWORD *)&Str2[8] = 0xC19569CD306DA5FEuLL;
    v52.m128_u64[0] = 0x56B2A4B01C3D880BLL;
    v55 = 0xC19569B95308CF9CuLL;
    v52.m128_u64[1] = 0xC19569B95308CF9CuLL;
    *(__m128 *)Str2 = _mm_xor_ps(*(__m128 *)Str2, v52);
    sub_1801965A0(a1, 1, Str2);
  }
  v4 = *(_QWORD *)(a1 + 88);
  if ( v4 >= *(_QWORD *)(a1 + 96) )
    v4 = qword_1804F44E0;
  v5 = *(_DWORD *)(v4 + 12);
  if ( v5 == 8 )
  {
    v6 = (unsigned __int64 *)(*(_QWORD *)v4 + 16LL);
  }
  else if ( v5 == 2 )
  {
    v6 = *(unsigned __int64 **)v4;
  }
  else
  {
    v6 = nullptr;
  }
  v7 = *v6;
  v52.m128_u64[0] = v7;
  memset(v71, 0, 44);
  LODWORD(v71[0]) = (__int64)*(float *)(v7 + 96);
  HIDWORD(v71[0]) = (__int64)*(float *)(v7 + 100);
  v71[1] = 0x100000001LL;
  v8 = 28;
  v71[2] = 0x10000001CLL;
  HIDWORD(v71[3]) = 0;
  LODWORD(v71[4]) = 40;
  (*(void (__fastcall **)(__int64, _QWORD *, _QWORD, unsigned __int64))(*(_QWORD *)qword_1804F70C8 + 40LL))(
    qword_1804F70C8,
    v71,
    0,
    v7 + 288);
  v9 = *(_QWORD *)(v7 + 288);
  if ( v9 != 0 )
  {
    (*(void (__fastcall **)(__int64, __int64, _QWORD, unsigned __int64))(*(_QWORD *)qword_1804F70C8 + 72LL))(
      qword_1804F70C8,
      v9,
      0,
      v7 + 296);
    (*(void (__fastcall **)(__int64, _QWORD, _QWORD, unsigned __int64))(*(_QWORD *)qword_1804F70C8 + 56LL))(
      qword_1804F70C8,
      *(_QWORD *)(v7 + 288),
      0,
      v7 + 304);
    ppCode = nullptr;
    v57 = nullptr;
    ppErrorMsgs = nullptr;
    *(_QWORD *)Str2 = 0x56B294EF2962FB7DLL;
    *(_QWORD *)&Str2[8] = 0xC19569B95308CF9CuLL;
    *(_QWORD *)pEntrypoint = 0x56B2A4B01C3D880BLL;
    *(_QWORD *)&pEntrypoint[8] = 0xC19569B95308CF9CuLL;
    *(__m128 *)Str2 = _mm_xor_ps(*(__m128 *)Str2, *(__m128 *)pEntrypoint);
    *(_QWORD *)pEntrypoint = 0x56B2A4B07254E966LL;
    *(_QWORD *)&pEntrypoint[8] = 0xC19569B95308CF9CuLL;
    v59.m128_u64[0] = 0x56B2A4B01C3D880BLL;
    v55 = 0xC19569B95308CF9CuLL;
    v59.m128_u64[1] = 0xC19569B95308CF9CuLL;
    *(__m128 *)pEntrypoint = _mm_xor_ps(*(__m128 *)pEntrypoint, v59);
    v10 = (_QWORD *)(v7 + 24);
    if ( *(_QWORD *)(v7 + 48) > 0xFu )
      v10 = (_QWORD *)*v10;
    if ( D3DCompile(
           v10,
           *(_QWORD *)(v7 + 40),
           nullptr,
           nullptr,
           nullptr,
           pEntrypoint,
           Str2,
           0,
           0,
           &ppCode,
           &ppErrorMsgs) < 0 )
    {
      if ( ppErrorMsgs != nullptr )
      {
        v47 = (__m128 *)((__int64 (*)(void))ppErrorMsgs->lpVtbl->GetBufferPointer)();
      }
      else
      {
        v63.m128_u64[0] = 0x2592DCD5684FED7DLL;
        v63.m128_u64[1] = 0xAEF649CB366CAEF4uLL;
        v64.m128_u64[0] = 0xA9ACFF2BAFFAF728uLL;
        v64.m128_u64[1] = 0xAFE7495AF7CCAAF0uLL;
        v65.m128_u64[0] = 0x94260ACC03A81BBFuLL;
        v65.m128_u64[1] = 0xA61A16C5960C7FB0uLL;
        v66.m128_u64[0] = 0x56B2A4B01C3D880BLL;
        v66.m128_u64[1] = 0xC19569B95308CF9CuLL;
        v67.m256i_i64[0] = 0xC6C58B4AC3938745uLL;
        v67.m256i_i64[1] = 0xCB82253396AA8A9EuLL;
        v67.m256i_i64[2] = 0x94260ACC03A81BBFuLL;
        v55 = 0xA61A16C5960C7FB0uLL;
        v67.m256i_i64[3] = 0xA61A16C5960C7FB0uLL;
        v63 = _mm_xor_ps(v63, v66);
        v64 = _mm_xor_ps(v64, *(__m128 *)v67.m256i_i8);
        v65 = _mm_xor_ps(v65, *(__m128 *)&v67.m256i_u64[2]);
        v47 = &v63;
      }
      sub_180095C30(&v68, v47);
      if ( ppErrorMsgs != nullptr )
        ((void (__fastcall *)(ID3DBlob *))ppErrorMsgs->lpVtbl->Release)(ppErrorMsgs);
      if ( ppCode != nullptr )
        ((void (__fastcall *)(ID3DBlob *))ppCode->lpVtbl->Release)(ppCode);
      v48 = sub_180095A80(&v68);
      *(_QWORD *)Str2 = 0x56B2A4B01C3DFB2ELL;
      *(_QWORD *)&Str2[8] = 0xC19569B95308CF9CuLL;
      v52.m128_u64[0] = 0x56B2A4B01C3D880BLL;
      v55 = 0xC19569B95308CF9CuLL;
      v52.m128_u64[1] = 0xC19569B95308CF9CuLL;
      *(__m128 *)Str2 = _mm_xor_ps(*(__m128 *)Str2, v52);
      sub_180196CE0(a1, Str2, v48);
    }
    if ( ppErrorMsgs != nullptr )
    {
      ((void (*)(void))ppErrorMsgs->lpVtbl->Release)();
      ppErrorMsgs = nullptr;
    }
    *(_QWORD *)Str2 = 0x56B294EF2962FB7BLL;
    *(_QWORD *)&Str2[8] = 0xC19569B95308CF9CuLL;
    *(_QWORD *)pEntrypoint = 0x56B2A4B01C3D880BLL;
    *(_QWORD *)&pEntrypoint[8] = 0xC19569B95308CF9CuLL;
    *(__m128 *)Str2 = _mm_xor_ps(*(__m128 *)Str2, *(__m128 *)pEntrypoint);
    *(_QWORD *)pEntrypoint = 0x56B2A4B07254E966LL;
    *(_QWORD *)&pEntrypoint[8] = 0xC19569B95308CF9CuLL;
    v59.m128_u64[0] = 0x56B2A4B01C3D880BLL;
    v55 = 0xC19569B95308CF9CuLL;
    v59.m128_u64[1] = 0xC19569B95308CF9CuLL;
    *(__m128 *)pEntrypoint = _mm_xor_ps(*(__m128 *)pEntrypoint, v59);
    v11 = (_QWORD *)(v7 + 56);
    if ( *(_QWORD *)(v7 + 80) > 0xFu )
      v11 = (_QWORD *)*v11;
    if ( D3DCompile(v11, *(_QWORD *)(v7 + 72), nullptr, nullptr, nullptr, pEntrypoint, Str2, 0, 0, &v57, &ppErrorMsgs) < 0 )
    {
      if ( ppErrorMsgs != nullptr )
      {
        v45 = (__m128 *)((__int64 (*)(void))ppErrorMsgs->lpVtbl->GetBufferPointer)();
      }
      else
      {
        v61.m128_u64[0] = 0x3EC184DC7945E17BLL;
        v61.m128_u64[1] = 0xACFA0A99216DABFDuLL;
        v62.m128_u64[0] = 0xA8AAE23EA2FFEE35uLL;
        v62.m128_u64[1] = 0xCBE6405FFFCBECBEuLL;
        v53.m128_u64[0] = 0x56B2A4B01C3D880BLL;
        v53.m128_u64[1] = 0xC19569B95308CF9CuLL;
        v54.m128_u64[0] = 0xC6C58B4AC3938745uLL;
        v55 = 0xCB82253396AA8A9EuLL;
        v54.m128_u64[1] = 0xCB82253396AA8A9EuLL;
        v61 = _mm_xor_ps(v61, v53);
        v62 = _mm_xor_ps(v62, v54);
        v45 = &v61;
      }
      sub_180095C30(&v68, v45);
      if ( ppErrorMsgs != nullptr )
        ((void (__fastcall *)(ID3DBlob *))ppErrorMsgs->lpVtbl->Release)(ppErrorMsgs);
      if ( v57 != nullptr )
        ((void (__fastcall *)(ID3DBlob *))v57->lpVtbl->Release)(v57);
      if ( ppCode != nullptr )
        ((void (__fastcall *)(ID3DBlob *))ppCode->lpVtbl->Release)(ppCode);
      v46 = sub_180095A80(&v68);
      *(_QWORD *)Str2 = 0x56B2A4B01C3DFB2ELL;
      *(_QWORD *)&Str2[8] = 0xC19569B95308CF9CuLL;
      v52.m128_u64[0] = 0x56B2A4B01C3D880BLL;
      v55 = 0xC19569B95308CF9CuLL;
      v52.m128_u64[1] = 0xC19569B95308CF9CuLL;
      *(__m128 *)Str2 = _mm_xor_ps(*(__m128 *)Str2, v52);
      sub_180196CE0(a1, Str2, v46);
    }
    if ( ppErrorMsgs != nullptr )
    {
      ((void (*)(void))ppErrorMsgs->lpVtbl->Release)();
      ppErrorMsgs = nullptr;
    }
    v12 = *(_QWORD *)qword_1804F70C8;
    v13 = ((__int64 (__fastcall *)(ID3DBlob *))ppCode->lpVtbl->GetBufferSize)(ppCode);
    v14 = ((__int64 (__fastcall *)(ID3DBlob *))ppCode->lpVtbl->GetBufferPointer)(ppCode);
    (*(void (__fastcall **)(__int64, __int64, __int64, _QWORD, unsigned __int64))(v12 + 96))(
      qword_1804F70C8,
      v14,
      v13,
      0,
      v7 + 104);
    v15 = *(_QWORD *)qword_1804F70C8;
    v16 = ((__int64 (__fastcall *)(ID3DBlob *))v57->lpVtbl->GetBufferSize)(v57);
    v17 = ((__int64 (__fastcall *)(ID3DBlob *))v57->lpVtbl->GetBufferPointer)(v57);
    (*(void (__fastcall **)(__int64, __int64, __int64, _QWORD, unsigned __int64))(v15 + 120))(
      qword_1804F70C8,
      v17,
      v16,
      0,
      v7 + 112);
    v55 = v7 + 192;
    sub_180262910(v7 + 192);
    v18 = (__int64 *)(v7 + 168);
    *(_QWORD *)Str2 = v7 + 168;
    v19 = *(_QWORD *)(v7 + 168);
    if ( v19 != *(_QWORD *)(v7 + 176) )
      *(_QWORD *)(v7 + 176) = v19;
    *(_BYTE *)(v7 + 257) = 0;
    v20 = (_QWORD *)(v7 + 160);
    v21 = *(_QWORD *)(v7 + 160);
    if ( v21 != 0 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v21 + 16LL))(v21);
      *v20 = 0;
    }
    v22 = (_QWORD *)(v7 + 272);
    v23 = *(_QWORD *)(v7 + 272);
    if ( v23 != 0 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v23 + 16LL))(v23);
      *v22 = 0;
    }
    v24 = (_QWORD *)(v7 + 264);
    v25 = *(_QWORD *)(v7 + 264);
    if ( v25 != 0 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v25 + 16LL))(v25);
      *v24 = 0;
    }
    v26 = *(_QWORD *)(v7 + 280);
    if ( v26 != 0 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v26 + 16LL))(v26);
      *(_QWORD *)(v7 + 280) = 0;
    }
    ppReflector = nullptr;
    v27 = ((__int64 (__fastcall *)(ID3DBlob *))v57->lpVtbl->GetBufferSize)(v57);
    v28 = (const void *)((__int64 (__fastcall *)(ID3DBlob *))v57->lpVtbl->GetBufferPointer)(v57);
    if ( D3DReflect(v28, v27, &pInterface, &ppReflector) >= 0 && ppReflector != nullptr )
    {
      memset(v77, 0, sizeof(v77));
      (*(void (__fastcall **)(void *, _DWORD *))(*(_QWORD *)ppReflector + 24LL))(ppReflector, v77);
      v29 = 0;
      v59.m128_i32[0] = 0;
      if ( v77[6] != 0 )
      {
        do
        {
          v66 = 0;
          memset(&v67, 0, 24);
          if ( (*(int (__fastcall **)(void *, __int64, __m128 *))(*(_QWORD *)ppReflector + 48LL))(
                 ppReflector,
                 v29,
                 &v66) >= 0 )
          {
            if ( v66.m128_i32[2] == 2 )
            {
              if ( v66.m128_i32[3] == 0 )
                *(_BYTE *)(v7 + 257) = 1;
            }
            else if ( v66.m128_u64[1] == 0x100000000LL )
            {
              v30 = (*(__int64 (__fastcall **)(void *, unsigned __int64))(*(_QWORD *)ppReflector + 40LL))(
                      ppReflector,
                      v66.m128_u64[0]);
              *(_QWORD *)pEntrypoint = v30;
              v61 = 0;
              v62.m128_u64[0] = 0;
              if ( v30 != 0 && (**(int (__fastcall ***)(__int64, __m128 *))v30)(v30, &v61) >= 0 )
              {
                v49[0] = 0;
                sub_18012D940(v18, (v62.m128_i32[0] + 15) & 0xFFFFFFF0, v49);
                v31 = 0;
                if ( v61.m128_i32[3] != 0 )
                {
                  do
                  {
                    v32 = (int (__fastcall ***)(_QWORD, char **))(*(__int64 (__fastcall **)(__int64, _QWORD))(*(_QWORD *)v30 + 8LL))(
                                                                   v30,
                                                                   v31);
                    v33 = v32;
                    *(_OWORD *)Str = 0;
                    memset(v73, 0, sizeof(v73));
                    if ( v32 != nullptr && (**v32)(v32, Str) >= 0 )
                    {
                      v63 = 0;
                      v64 = 0;
                      v65.m128_u64[0] = 0;
                      v34 = (void (__fastcall ***)(_QWORD, __m128 *))((__int64 (__fastcall *)(int (__fastcall ***)(_QWORD, char **)))(*v33)[1])(v33);
                      if ( v34 != nullptr )
                        (**v34)(v34, &v63);
                      v35 = (int)Str[1];
                      v36 = HIDWORD(Str[1]);
                      v37 = v63.m128_i32[2];
                      v38 = v63.m128_i32[3];
                      v39 = v63.m128_i32[1];
                      v68 = 0;
                      v69 = 0;
                      v70 = 0;
                      v40 = strlen(Str[0]);
                      sub_180095F90(&v68, Str[0], v40);
                      v41 = *(_DWORD **)sub_1802629E0(v55, &v53, &v68);
                      v41[12] = v35;
                      v41[13] = v36;
                      v41[14] = v37;
                      v41[15] = v38;
                      v41[16] = v39;
                      sub_1800960E0(&v68);
                    }
                    ++v31;
                    v30 = *(_QWORD *)pEntrypoint;
                  }
                  while ( v31 < v61.m128_i32[3] );
                  v7 = v52.m128_u64[0];
                  v18 = *(__int64 **)Str2;
                }
              }
            }
          }
          v29 = (unsigned int)(v59.m128_i32[0] + 1);
          v59.m128_i32[0] = v29;
        }
        while ( (unsigned int)v29 < v77[6] );
        v8 = 28;
        v24 = (_QWORD *)(v7 + 264);
        v20 = (_QWORD *)(v7 + 160);
        v22 = (_QWORD *)(v7 + 272);
      }
      (*(void (__fastcall **)(void *))(*(_QWORD *)ppReflector + 16LL))(ppReflector);
    }
    v42 = *v18;
    v43 = *(_QWORD *)(v7 + 176);
    if ( *v18 != v43 )
    {
      v62.m128_u64[0] = 0;
      v61.m128_i32[0] = v43 - v42;
      *(unsigned __int64 *)((char *)v61.m128_u64 + 4) = 0x400000002LL;
      v61.m128_i32[3] = 0x10000;
      (*(void (__fastcall **)(__int64, __m128 *, _QWORD, _QWORD *))(*(_QWORD *)qword_1804F70C8 + 24LL))(
        qword_1804F70C8,
        &v61,
        0,
        v20);
      *(_BYTE *)(v7 + 256) = 1;
    }
    if ( *(_BYTE *)(v7 + 257) != 0 )
    {
      if ( qword_1804F70C0 != 0 )
      {
        v55 = 0;
        (*(void (__fastcall **)(__int64, unsigned __int64 *))(*(_QWORD *)qword_1804F70C0 + 56LL))(qword_1804F70C0, &v55);
        if ( v55 != 0 )
        {
          v59.m128_u64[0] = 0;
          if ( (**(int (__fastcall ***)(unsigned __int64, void *, __m128 *))v55)(v55, &unk_180483638, &v59) >= 0
            && v59.m128_u64[0] != 0 )
          {
            v66 = 0;
            memset(&v67, 0, 28);
            (*(void (__fastcall **)(unsigned __int64, __m128 *))(*(_QWORD *)v59.m128_u64[0] + 80LL))(
              v59.m128_u64[0],
              &v66);
            v8 = v67.m256i_i32[0];
            (*(void (__fastcall **)(unsigned __int64))(*(_QWORD *)v59.m128_u64[0] + 16LL))(v59.m128_u64[0]);
          }
          (*(void (__fastcall **)(unsigned __int64))(*(_QWORD *)v55 + 16LL))(v55);
        }
      }
      *(unsigned __int64 *)((char *)v64.m128_u64 + 4) = 1;
      *(unsigned __int64 *)((char *)v65.m128_u64 + 4) = 0;
      v63.m128_i32[0] = (__int64)*(float *)(v7 + 96);
      v63.m128_i32[1] = (__int64)*(float *)(v7 + 100);
      v63.m128_u64[1] = 0x100000001LL;
      v64.m128_i32[0] = v8;
      v64.m128_i32[3] = 0;
      v65.m128_i32[0] = 8;
      (*(void (__fastcall **)(__int64, __m128 *, _QWORD, _QWORD *))(*(_QWORD *)qword_1804F70C8 + 40LL))(
        qword_1804F70C8,
        &v63,
        0,
        v24);
      if ( *v24 != 0 )
        (*(void (__fastcall **)(__int64, _QWORD, _QWORD, _QWORD *))(*(_QWORD *)qword_1804F70C8 + 56LL))(
          qword_1804F70C8,
          *v24,
          0,
          v22);
      *(_QWORD *)v73 = 0;
      memset(&v73[3], 0, 20);
      *(__int128 *)Str = xmmword_180493C30;
      v73[2] = 1;
      v74 = 2139095039;
      (*(void (__fastcall **)(__int64, char **, unsigned __int64))(*(_QWORD *)qword_1804F70C8 + 184LL))(
        qword_1804F70C8,
        Str,
        v7 + 280);
    }
    ((void (__fastcall *)(ID3DBlob *))ppCode->lpVtbl->Release)(ppCode);
    ((void (__fastcall *)(ID3DBlob *))v57->lpVtbl->Release)(v57);
    v76 = 0;
    v75[0] = 32;
    v75[1] = 2;
    v75[2] = 4;
    v75[3] = 0x10000;
    (*(void (__fastcall **)(__int64, _DWORD *, _QWORD, unsigned __int64))(*(_QWORD *)qword_1804F70C8 + 24LL))(
      qword_1804F70C8,
      v75,
      0,
      v7 + 120);
  }
  return 0;
}
