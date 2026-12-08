HMODULE __fastcall sub_180321A40(wchar_t *String)
{
  HMODULE v2; // rbp
  HMODULE result; // rax
  HMODULE v4; // rdi
  HMODULE (__stdcall *LoadLibraryExW)(LPCWSTR, HANDLE, DWORD); // r14
  UINT SystemDirectoryW; // eax
  UINT v7; // r15d
  __int64 v8; // rsi
  __int64 v9; // rdx
  WCHAR *v10; // rax
  WCHAR *v11; // rdi
  __int64 v12; // rax
  char *v14; // rsi
  WCHAR v15; // ax
  HMODULE LibraryW; // rax

  v2 = nullptr;
  result = GetModuleHandleW(L"kernel32");
  v4 = result;
  if ( result != nullptr )
  {
    LoadLibraryExW = (HMODULE (__stdcall *)(LPCWSTR, HANDLE, DWORD))GetProcAddress(result, "LoadLibraryExW");
    if ( wcspbrk(String, L"\\/") != nullptr )
    {
      if ( LoadLibraryExW != nullptr )
        return (HMODULE)((__int64 (__fastcall *)(wchar_t *, _QWORD, __int64))LoadLibraryExW)(String, 0, 8);
      else
        return LoadLibraryW(String);
    }
    else if ( LoadLibraryExW != nullptr && GetProcAddress(v4, "AddDllDirectory") != nullptr )
    {
      return (HMODULE)((__int64 (__fastcall *)(wchar_t *, _QWORD, __int64))LoadLibraryExW)(String, 0, 2048);
    }
    else
    {
      SystemDirectoryW = GetSystemDirectoryW(nullptr, 0);
      v7 = SystemDirectoryW;
      if ( SystemDirectoryW != 0 )
      {
        v8 = -1;
        v9 = -1;
        do
          ++v9;
        while ( String[v9] != 0 );
        v10 = (WCHAR *)off_1804E4138(2 * (v9 + SystemDirectoryW + 1));
        v11 = v10;
        if ( v10 != nullptr && GetSystemDirectoryW(v10, v7) != 0 )
        {
          v12 = -1;
          while ( v11[++v12] != 0 )
            ;
          *(_DWORD *)&v11[v12] = 92;
          do
            ++v8;
          while ( v11[v8] != 0 );
          v14 = (char *)v11 + 2 * v8 - (_QWORD)String;
          do
          {
            v15 = *String;
            *(wchar_t *)((char *)String + (_QWORD)v14) = *String;
            ++String;
          }
          while ( v15 != 0 );
          if ( LoadLibraryExW != nullptr )
            LibraryW = (HMODULE)((__int64 (__fastcall *)(WCHAR *, _QWORD, __int64))LoadLibraryExW)(v11, 0, 8);
          else
            LibraryW = LoadLibraryW(v11);
          v2 = LibraryW;
        }
        off_1804E4140(v11);
      }
      return v2;
    }
  }
  return result;
}
