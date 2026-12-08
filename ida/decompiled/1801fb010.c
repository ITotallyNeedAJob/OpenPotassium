_QWORD *__fastcall sub_1801FB010(HKEY *a1, _QWORD *a2, __int64 a3)
{
  const WCHAR *v6; // r8
  unsigned int ValueW; // eax
  unsigned __int64 v8; // rdx
  unsigned __int64 v9; // rdi
  _QWORD *v10; // rcx
  __int64 v11; // rcx
  unsigned __int64 v12; // r9
  _QWORD *v13; // r8
  _WORD *v14; // rdi
  void *pvData; // rax
  const WCHAR *v16; // r8
  unsigned int v17; // eax
  unsigned __int64 v18; // r8
  unsigned __int64 v19; // rcx
  unsigned __int64 v20; // rdi
  _QWORD *v21; // r9
  _WORD *v22; // rdi
  __int64 i; // rcx
  __m128 v25; // [rsp+50h] [rbp-79h] BYREF
  __m128 v26; // [rsp+60h] [rbp-69h]
  __m128 v27; // [rsp+70h] [rbp-59h]
  __m128 v28; // [rsp+80h] [rbp-49h]
  int v29; // [rsp+90h] [rbp-39h]
  __m128 pExceptionObject; // [rsp+A0h] [rbp-29h] BYREF
  __m128 v31; // [rsp+B0h] [rbp-19h]
  __m128 v32; // [rsp+C0h] [rbp-9h]
  __m128 v33; // [rsp+D0h] [rbp+7h]
  _QWORD *v34; // [rsp+E0h] [rbp+17h]
  DWORD pcbData; // [rsp+E8h] [rbp+1Fh] BYREF

  v34 = a2;
  *(_OWORD *)a2 = 0;
  a2[2] = 0;
  a2[3] = 7;
  *(_WORD *)a2 = 0;
  v29 = 1;
  pcbData = 0;
  do
  {
    v6 = (const WCHAR *)a3;
    if ( *(_QWORD *)(a3 + 24) > 7u )
      v6 = *(const WCHAR **)a3;
    ValueW = RegGetValueW(*a1, nullptr, v6, 2u, nullptr, nullptr, &pcbData);
    if ( ValueW != 0 )
    {
      v25.m128_u64[0] = 0x99F913C379250810uLL;
      v25.m128_u64[1] = 0xF58A54E91E9AC74DuLL;
      v26.m128_u64[0] = 0xCDF7C03D93425674uLL;
      v26.m128_u64[1] = 0xA609065BA5195882uLL;
      v27.m128_u64[0] = 0x1CF9892C6D9D9A50LL;
      v27.m128_u64[1] = 0x1C3C56A2D655822CLL;
      v28.m128_u64[0] = 0x6E5161A13906E1F0LL;
      v28.m128_u64[1] = 0x9116F1D3C788507LL;
      pExceptionObject.m128_u64[0] = 0xFED967AC174B6953uLL;
      pExceptionObject.m128_u64[1] = 0x86AA31816ABAB328uLL;
      v31.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
      v31.m128_u64[1] = 0xC860742FD6393DEAuLL;
      v32.m128_u64[0] = 0x269CFC400CEBBA37LL;
      v32.m128_u64[1] = 0x4A4833E5B130D00CLL;
      v33.m128_u64[0] = 0xF3741F65C738D91LL;
      v33.m128_u64[1] = 0x9116F33581DE96ELL;
      v25 = _mm_xor_ps(v25, pExceptionObject);
      v26 = _mm_xor_ps(v26, v31);
      v27 = _mm_xor_ps(v27, v32);
      v28 = _mm_xor_ps(v28, v33);
      sub_1801FB5C0(&pExceptionObject, ValueW, &v25);
      throw (bnswjl::WjlJchjuynts *)&pExceptionObject;
    }
    v8 = (unsigned __int64)pcbData >> 1;
    v9 = a2[2];
    if ( v8 > v9 )
    {
      v11 = v8 - v9;
      v12 = a2[3];
      if ( v8 - v9 > v12 - v9 )
      {
        sub_1801F76C0(a2);
      }
      else
      {
        a2[2] = v8;
        v13 = a2;
        if ( v12 > 7 )
          v13 = (_QWORD *)*a2;
        v14 = (_WORD *)v13 + v9;
        if ( v11 != 0 )
        {
          while ( v11 != 0 )
          {
            *v14++ = 0;
            --v11;
          }
        }
        *((_WORD *)v13 + v8) = 0;
      }
    }
    else
    {
      a2[2] = v8;
      v10 = a2;
      if ( a2[3] > 7u )
        v10 = (_QWORD *)*a2;
      *((_WORD *)v10 + v8) = 0;
    }
    pvData = a2;
    if ( a2[3] > 7u )
      pvData = (void *)*a2;
    v16 = (const WCHAR *)a3;
    if ( *(_QWORD *)(a3 + 24) > 7u )
      v16 = *(const WCHAR **)a3;
    v17 = RegGetValueW(*a1, nullptr, v16, 2u, nullptr, pvData, &pcbData);
  }
  while ( v17 == 234 );
  if ( v17 != 0 )
  {
    v25.m128_u64[0] = 0x99F913C379250810uLL;
    v25.m128_u64[1] = 0xF58A54E91E9AC74DuLL;
    v26.m128_u64[0] = 0xD8A18635DD4E5E69uLL;
    v26.m128_u64[1] = 0xAF05260FEC5C4886uLL;
    v27.m128_u64[0] = 0x43E990215A9FDF70LL;
    v27.m128_u64[1] = 0x2E2D5F8CD056F05BLL;
    v28.m128_u64[0] = 0xF3741F65C738DBFLL;
    v28.m128_u64[1] = 0x9116F33581DE96ELL;
    pExceptionObject.m128_u64[0] = 0xFED967AC174B6953uLL;
    pExceptionObject.m128_u64[1] = 0x86AA31816ABAB328uLL;
    v31.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
    v31.m128_u64[1] = 0xC860742FD6393DEAuLL;
    v32.m128_u64[0] = 0x269CFC400CEBBA37LL;
    v32.m128_u64[1] = 0x4A4833E5B130D00CLL;
    v33.m128_u64[0] = 0xF3741F65C738D91LL;
    v33.m128_u64[1] = 0x9116F33581DE96ELL;
    v25 = _mm_xor_ps(v25, pExceptionObject);
    v26 = _mm_xor_ps(v26, v31);
    v27 = _mm_xor_ps(v27, v32);
    v28 = _mm_xor_ps(v28, v33);
    sub_1801FB5C0(&pExceptionObject, v17, &v25);
    throw (bnswjl::WjlJchjuynts *)&pExceptionObject;
  }
  v18 = ((unsigned __int64)pcbData >> 1) - 1;
  v19 = a2[2];
  if ( v18 > v19 )
  {
    v20 = a2[3];
    if ( v18 - v19 > v20 - v19 )
    {
      sub_1801F76C0(a2);
    }
    else
    {
      a2[2] = v18;
      if ( v20 <= 7 )
        v21 = a2;
      else
        v21 = (_QWORD *)*a2;
      v22 = (_WORD *)v21 + v19;
      if ( v18 != v19 )
      {
        for ( i = v18 - v19; i != 0; --i )
          *v22++ = 0;
      }
      *((_WORD *)v21 + v18) = 0;
    }
  }
  else
  {
    a2[2] = v18;
    if ( a2[3] <= 7u )
      *((_WORD *)a2 + v18) = 0;
    else
      *(_WORD *)(*a2 + 2 * v18) = 0;
  }
  return a2;
}
