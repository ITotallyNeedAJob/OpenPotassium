__int64 __fastcall sub_180337530(LPCCH lpMultiByteStr, LPCCH a2)
{
  __m128i v4; // xmm6
  void *v5; // rsi
  void *v6; // rbx
  __m128i v8; // [rsp+20h] [rbp-48h] BYREF
  __int128 v9; // [rsp+30h] [rbp-38h] BYREF
  _BYTE v10[16]; // [rsp+40h] [rbp-28h] BYREF

  v4 = *(__m128i *)sub_180329F00(&v9);
  v5 = (void *)sub_180336680(lpMultiByteStr);
  v6 = (void *)sub_180336680(a2);
  if ( MoveFileExW((LPCWSTR)v5, (LPCWSTR)v6, 1u) )
  {
LABEL_4:
    if ( v5 != nullptr )
      free(v5);
    if ( v6 != nullptr )
      free(v6);
    return 0;
  }
  else
  {
    while ( 1 )
    {
      v8 = v4;
      v9 = *(_OWORD *)sub_180329F00(v10);
      if ( (unsigned __int64)sub_180329F90(&v9, &v8) > 0x3E8 )
        break;
      Sleep(1u);
      if ( MoveFileExW((LPCWSTR)v5, (LPCWSTR)v6, 1u) )
        goto LABEL_4;
    }
    if ( v5 != nullptr )
      free(v5);
    if ( v6 != nullptr )
      free(v6);
    return 1;
  }
}
