__int64 __fastcall sub_1800C1DC0(__int64 a1)
{
  void *v2; // rcx
  HANDLE ClipboardData; // rax
  void *v5; // rsi
  const WCHAR *v6; // rax
  const WCHAR *v7; // rbp
  __int64 cbMultiByte; // rbx

  v2 = *(void **)(a1 + 9896);
  if ( v2 != nullptr )
  {
    *(_QWORD *)(a1 + 9888) = 0;
    free(v2);
    *(_QWORD *)(a1 + 9896) = 0;
  }
  if ( !OpenClipboard(nullptr) )
    return 0;
  ClipboardData = GetClipboardData(0xDu);
  v5 = ClipboardData;
  if ( ClipboardData != nullptr )
  {
    v6 = (const WCHAR *)GlobalLock(ClipboardData);
    v7 = v6;
    if ( v6 != nullptr )
    {
      cbMultiByte = (unsigned int)WideCharToMultiByte(0xFDE9u, 0, v6, -1, nullptr, 0, nullptr, nullptr);
      sub_1800C35B0(a1 + 9888, cbMultiByte);
      WideCharToMultiByte(0xFDE9u, 0, v7, -1, *(LPSTR *)(a1 + 9896), cbMultiByte, nullptr, nullptr);
    }
    GlobalUnlock(v5);
    CloseClipboard();
    return *(_QWORD *)(a1 + 9896);
  }
  else
  {
    CloseClipboard();
    return 0;
  }
}
