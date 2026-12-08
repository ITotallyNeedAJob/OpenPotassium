__int64 __fastcall sub_1801FB810(__int64 a1)
{
  __int64 v2; // rdi
  size_t v3; // rax
  const CHAR *v4; // rcx
  HANDLE FileA; // r15
  size_t v6; // rax
  size_t v7; // rax
  DWORD v8; // esi
  unsigned int *v9; // r13
  size_t v10; // rax
  __int64 v11; // rax
  size_t v12; // rax
  char *v13; // rdi
  size_t v14; // rax
  unsigned __int8 v16; // [rsp+48h] [rbp-B8h]
  LPCSTR lpFileName[3]; // [rsp+50h] [rbp-B0h] BYREF
  unsigned __int64 v18; // [rsp+68h] [rbp-98h]
  char Str[16]; // [rsp+70h] [rbp-90h] BYREF
  __m128 v20; // [rsp+80h] [rbp-80h]
  __m128 v21; // [rsp+90h] [rbp-70h] BYREF
  __m128 v22; // [rsp+B0h] [rbp-50h] BYREF
  __m128 v23; // [rsp+C0h] [rbp-40h]
  DWORD BytesReturned; // [rsp+D4h] [rbp-2Ch] BYREF
  int InBuffer; // [rsp+D8h] [rbp-28h] BYREF
  __int64 v26; // [rsp+DCh] [rbp-24h]
  __int64 OutBuffer; // [rsp+E8h] [rbp-18h] BYREF

  v2 = sub_180120460(&v21);
  *(_QWORD *)Str = 0x8DA00FFC4B65350FuLL;
  *(_QWORD *)&Str[8] = 0xF0C343C506DBD041uLL;
  v20.m128_u64[0] = 0xB9D7A652B3272C78uLL;
  v20.m128_u64[1] = 0xC860742FD6393DEAuLL;
  v22.m128_u64[0] = 0xFED967AC174B6953uLL;
  v22.m128_u64[1] = 0x86AA31816ABAB328uLL;
  v23.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
  v23.m128_u64[1] = 0xC860742FD6393DEAuLL;
  *(__m128 *)Str = _mm_xor_ps(*(__m128 *)Str, v22);
  v20 = _mm_xor_ps(v20, v23);
  v22 = 0;
  v23 = 0u;
  v3 = strlen(Str);
  sub_180095F90(&v22, Str, v3);
  sub_180221DA0(lpFileName, v16, &v22, v2);
  v4 = (const CHAR *)lpFileName;
  if ( v18 > 0xF )
    v4 = lpFileName[0];
  FileA = CreateFileA(v4, 0, 3u, nullptr, 3u, 0, nullptr);
  sub_1800960E0(lpFileName);
  sub_1800960E0(&v22);
  sub_1800960E0(&v21);
  if ( FileA == (HANDLE)-1LL )
  {
    v21.m128_u64[0] = 0xFEB710C379200706uLL;
    v21.m128_u64[1] = 0x86AA31816ABAB328uLL;
    lpFileName[0] = (LPCSTR)0xFED967AC174B6953LL;
    lpFileName[1] = (LPCSTR)0x86AA31816ABAB328LL;
    v21 = _mm_xor_ps(v21, *(__m128 *)lpFileName);
    *(_OWORD *)a1 = 0;
    *(_QWORD *)(a1 + 16) = 0;
    *(_QWORD *)(a1 + 24) = 0;
    v6 = strlen((const char *)&v21);
    sub_180095F90(a1, &v21, v6);
  }
  else
  {
    v22.m128_u64[0] = (unsigned __int64)CloseHandle;
    v22.m128_u64[1] = (unsigned __int64)FileA;
    v26 = 0;
    InBuffer = 0;
    OutBuffer = 0;
    BytesReturned = 0;
    if ( DeviceIoControl(FileA, 0x2D1400u, &InBuffer, 0xCu, &OutBuffer, 8u, &BytesReturned, nullptr) )
    {
      v8 = HIDWORD(OutBuffer);
      v9 = (unsigned int *)sub_1803DAAC0(HIDWORD(OutBuffer));
      memset(v9, 0, v8);
      v21.m128_u64[0] = (unsigned __int64)v9;
      memset(v9, 0, v8);
      if ( DeviceIoControl(FileA, 0x2D1400u, &InBuffer, 0xCu, v9, v8, &BytesReturned, nullptr) )
      {
        v11 = v9[8];
        if ( (_DWORD)v11 != 0 )
        {
          v13 = (char *)v9 + v11;
          *(_OWORD *)a1 = 0;
          *(_QWORD *)(a1 + 16) = 0;
          *(_QWORD *)(a1 + 24) = 0;
          v14 = strlen((const char *)v9 + v11);
          sub_180095F90(a1, v13, v14);
        }
        else
        {
          lpFileName[0] = (LPCSTR)0xFEB710C379200706LL;
          lpFileName[1] = (LPCSTR)0x86AA31816ABAB328LL;
          *(_QWORD *)Str = 0xFED967AC174B6953uLL;
          *(_QWORD *)&Str[8] = 0x86AA31816ABAB328uLL;
          *(__m128 *)lpFileName = _mm_xor_ps(*(__m128 *)lpFileName, *(__m128 *)Str);
          *(_OWORD *)a1 = 0;
          *(_QWORD *)(a1 + 16) = 0;
          *(_QWORD *)(a1 + 24) = 0;
          v12 = strlen((const char *)lpFileName);
          sub_180095F90(a1, lpFileName, v12);
        }
        j_j_free_0_0(v9);
      }
      else
      {
        lpFileName[0] = (LPCSTR)0xFEB710C379200706LL;
        lpFileName[1] = (LPCSTR)0x86AA31816ABAB328LL;
        *(_QWORD *)Str = 0xFED967AC174B6953uLL;
        *(_QWORD *)&Str[8] = 0x86AA31816ABAB328uLL;
        *(__m128 *)lpFileName = _mm_xor_ps(*(__m128 *)lpFileName, *(__m128 *)Str);
        *(_OWORD *)a1 = 0;
        *(_QWORD *)(a1 + 16) = 0;
        *(_QWORD *)(a1 + 24) = 0;
        v10 = strlen((const char *)lpFileName);
        sub_180095F90(a1, lpFileName, v10);
        j_j_free_0_0(v9);
      }
    }
    else
    {
      v21.m128_u64[0] = 0xFEB710C379200706uLL;
      v21.m128_u64[1] = 0x86AA31816ABAB328uLL;
      lpFileName[0] = (LPCSTR)0xFED967AC174B6953LL;
      lpFileName[1] = (LPCSTR)0x86AA31816ABAB328LL;
      v21 = _mm_xor_ps(v21, *(__m128 *)lpFileName);
      *(_OWORD *)a1 = 0;
      *(_QWORD *)(a1 + 16) = 0;
      *(_QWORD *)(a1 + 24) = 0;
      v7 = strlen((const char *)&v21);
      sub_180095F90(a1, &v21, v7);
    }
    if ( FileA != nullptr )
      CloseHandle(FileA);
  }
  return a1;
}
