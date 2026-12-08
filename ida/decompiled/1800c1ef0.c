BOOL __fastcall sub_1800C1EF0(__int64 a1, const CHAR *a2)
{
  BOOL result; // eax
  int cchWideChar; // esi
  HGLOBAL v5; // rax
  void *v6; // rbx
  WCHAR *lpWideCharStr; // rax

  result = OpenClipboard(nullptr);
  if ( result )
  {
    cchWideChar = MultiByteToWideChar(0xFDE9u, 0, a2, -1, nullptr, 0);
    v5 = GlobalAlloc(2u, 2LL * cchWideChar);
    v6 = v5;
    if ( v5 != nullptr )
    {
      lpWideCharStr = (WCHAR *)GlobalLock(v5);
      MultiByteToWideChar(0xFDE9u, 0, a2, -1, lpWideCharStr, cchWideChar);
      GlobalUnlock(v6);
      EmptyClipboard();
      if ( SetClipboardData(0xDu, v6) == nullptr )
        GlobalFree(v6);
    }
    return CloseClipboard();
  }
  return result;
}
