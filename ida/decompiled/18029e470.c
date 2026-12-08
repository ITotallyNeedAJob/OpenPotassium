signed __int32 __fastcall sub_18029E470(
        unsigned __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        __int64 *a4,
        __int64 a5,
        __int64 a6)
{
  signed __int32 result; // eax
  __int64 v9; // rdx
  signed __int32 v10; // ett
  unsigned __int128 v11; // kr00_16
  __int64 v12; // rcx
  __int64 v13; // rdx
  __int64 v14; // rbx
  __int64 (__fastcall *v15)(unsigned __int64, unsigned __int64, __int64, __int64 *, __int64, __int64); // r12
  __int64 v16; // r14
  bool v17; // cl
  __int64 v18; // rdx
  int v19; // edi
  __int64 v20; // rax
  __int64 v21; // r11
  __int64 v22; // r8
  CHAR *v23; // [rsp+30h] [rbp-D0h] BYREF
  _BYTE v24[8]; // [rsp+38h] [rbp-C8h] BYREF
  unsigned __int64 v25; // [rsp+40h] [rbp-C0h]
  CHAR Caption[16]; // [rsp+50h] [rbp-B0h] BYREF
  __m128 v27; // [rsp+60h] [rbp-A0h]
  __int64 v28; // [rsp+70h] [rbp-90h]
  __int64 v29; // [rsp+78h] [rbp-88h]
  __int64 v30; // [rsp+80h] [rbp-80h]
  CHAR Text[16]; // [rsp+90h] [rbp-70h] BYREF
  __m128 v32; // [rsp+A0h] [rbp-60h]
  __m128 v33; // [rsp+B0h] [rbp-50h]
  __m128 v34; // [rsp+C0h] [rbp-40h]
  __m128 v35; // [rsp+D0h] [rbp-30h]
  __m128 v36; // [rsp+E0h] [rbp-20h]
  __m128 v37; // [rsp+F0h] [rbp-10h]
  __m128 v38; // [rsp+100h] [rbp+0h]
  unsigned __int128 v39; // [rsp+110h] [rbp+10h] BYREF

  v30 = a3;
  v25 = a2;
  v29 = a5;
  result = a6;
  v28 = a6;
  v39 = 0;
  v9 = a4[1];
  if ( v9 != 0 && (result = *(_DWORD *)(v9 + 8)) != 0 )
  {
    while ( 1 )
    {
      v10 = result;
      result = _InterlockedCompareExchange((volatile signed __int32 *)(v9 + 8), result + 1, result);
      if ( v10 == result )
        break;
      if ( result == 0 )
        goto LABEL_5;
    }
    *(_QWORD *)&v39 = *a4;
    v14 = a4[1];
    *((_QWORD *)&v39 + 1) = v14;
    v11 = __PAIR128__(v14, v39);
  }
  else
  {
LABEL_5:
    v11 = v39;
  }
  if ( (_QWORD)v11 != 0 )
  {
    result = qword_1804FEF58;
    v12 = *(_QWORD *)(qword_1804FEF58 + 8);
    v13 = qword_1804FEF58;
    while ( *(_BYTE *)(v12 + 25) == 0 )
    {
      if ( *(_QWORD *)(v12 + 32) >= a1 )
      {
        v13 = v12;
        v12 = *(_QWORD *)v12;
      }
      else
      {
        v12 = *(_QWORD *)(v12 + 16);
      }
    }
    if ( *(_BYTE *)(v13 + 25) == 0 && a1 >= *(_QWORD *)(v13 + 32) && v13 != qword_1804FEF58 )
    {
      v15 = *(__int64 (__fastcall **)(unsigned __int64, unsigned __int64, __int64, __int64 *, __int64, __int64))(v13 + 40);
      if ( v15 != nullptr )
      {
        v16 = *(_QWORD *)(v11 + 40);
        v17 = !(*(_BYTE *)v16 >> 7);
        if ( (*(_BYTE *)(a1 + 56) & 8) != 0 )
        {
          v18 = *(_QWORD *)(*(_QWORD *)(*(_QWORD *)(v16 + 16) + 24LL) + 40LL);
          LODWORD(v23) = *(_DWORD *)(v18 + 1976) - (v18 + 1976);
          HIDWORD(v23) = *(_DWORD *)(v18 + 1980) - (v18 + 1976);
          v17 = *(_QWORD *)(v16 + 72) == *((_QWORD *)v23 + 9);
        }
        if ( !v17 )
        {
          if ( *(_DWORD *)(sub_18010E100(&v39) + 48) != 0 )
            sub_180195510(v16);
          *(_QWORD *)Caption = 0x74F19C99C0E6A8ABLL;
          *(_QWORD *)&Caption[8] = 0xF76FCB25D846E7CBuLL;
          v27.m128_u64[0] = 0x19EEEFCA788C9CFLL;
          v25 = 0xF76FA749B925C7B8uLL;
          v27.m128_u64[1] = 0xF76FA749B925C7B8uLL;
          *(__m128 *)Caption = _mm_xor_ps(*(__m128 *)Caption, v27);
          sub_180196CE0(v16, Caption, v22);
        }
        v24[0] = 0;
        *(_QWORD *)Caption = 0x73EBBE97C4E7A58DLL;
        *(_QWORD *)&Caption[8] = 0xF76FD42CCA44AFDBuLL;
        v27.m128_u64[0] = 0x19EEEFCA788C9CFLL;
        v27.m128_u64[1] = 0xF76FA749B925C7B8uLL;
        *(__m128 *)Caption = _mm_xor_ps(*(__m128 *)Caption, v27);
        v23 = Caption;
        if ( (unsigned __int8)sub_180288B70(qword_1804FEE88 + 8, &v23, v24) == 0 )
          goto LABEL_22;
        *(_QWORD *)Caption = 0x60F39C95C1E6A68CLL;
        *(_QWORD *)&Caption[8] = 0xF76FA749D74AAECCuLL;
        v27.m128_u64[0] = 0x19EEEFCA788C9CFLL;
        v27.m128_u64[1] = 0xF76FA749B925C7B8uLL;
        *(__m128 *)Caption = _mm_xor_ps(*(__m128 *)Caption, v27);
        *(_QWORD *)Text = 0x21EB818587EDBB8ELL;
        *(_QWORD *)&Text[8] = 0x8200DE69DC57B2CBuLL;
        v32.m128_u64[0] = 0xE90A206A672CE161uLL;
        v32.m128_u64[1] = 0x9FDDB43773AAC502uLL;
        v33.m128_u64[0] = 0x9D47AA4F14497966uLL;
        v33.m128_u64[1] = 0xBD1D44868118ACACuLL;
        v34.m128_u64[0] = 0x104ACF9909D5F0A7LL;
        v34.m128_u64[1] = 0xDC3C913F605236D6uLL;
        v35.m128_u64[0] = 0x19EEEFCA788C9CFLL;
        v35.m128_u64[1] = 0xF76FA749B925C7B8uLL;
        v36.m128_u64[0] = 0x867E001E094D9641uLL;
        v36.m128_u64[1] = 0xF0AFDC4353C5A222uLL;
        v37.m128_u64[0] = 0xF533C33834211E13uLL;
        v37.m128_u64[1] = 0xC86D64F5E870D88CuLL;
        v38.m128_u64[0] = 0x1075AAEA68BD93D5LL;
        v23 = (CHAR *)0xDC3C913F605236D6LL;
        v38.m128_u64[1] = 0xDC3C913F605236D6uLL;
        *(__m128 *)Text = _mm_xor_ps(*(__m128 *)Text, v35);
        v32 = _mm_xor_ps(v32, v36);
        v33 = _mm_xor_ps(v33, v37);
        v34 = _mm_xor_ps(v34, v38);
        result = MessageBoxA(nullptr, Text, Caption, 0x10031u);
        if ( result != 1 )
        {
          v19 = *(_DWORD *)(v11 + 48);
          if ( v19 >= 1 )
          {
            v20 = sub_1801A3C10(*(_QWORD *)(*(_QWORD *)(v16 + 72) + 1560LL), (unsigned int)v19);
            *(double *)v20 = (double)(*(_DWORD *)(v21 + 1576) & 0xFFFFFFF);
            *(_DWORD *)(v20 + 12) = 3;
            result = *(_DWORD *)(v21 + 1576);
            *(_DWORD *)(v21 + 1576) = result ^ (result ^ v19) & 0xFFFFFFF;
          }
        }
        else
        {
LABEL_22:
          result = v15(a1, v25, v30, a4, v29, v28);
        }
      }
    }
  }
  if ( *((_QWORD *)&v11 + 1) != 0 )
  {
    result = _InterlockedExchangeAdd((volatile signed __int32 *)(*((_QWORD *)&v11 + 1) + 8LL), 0xFFFFFFFF);
    if ( result == 1 )
    {
      result = (***((__int64 (__fastcall ****)(_QWORD))&v11 + 1))(*((_QWORD *)&v11 + 1));
      if ( _InterlockedExchangeAdd((volatile signed __int32 *)(*((_QWORD *)&v11 + 1) + 12LL), 0xFFFFFFFF) == 1 )
        return (*(__int64 (__fastcall **)(_QWORD))(**((_QWORD **)&v11 + 1) + 8LL))(*((_QWORD *)&v11 + 1));
    }
  }
  return result;
}
