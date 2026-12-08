__int64 __fastcall sub_180321BF0(char a1)
{
  __int64 result; // rax
  HMODULE LibraryW; // rsi
  HMODULE ModuleHandleW; // rax
  HMODULE v4; // rdi
  const wchar_t *v5; // rbx
  HMODULE (__stdcall *LoadLibraryExW)(LPCWSTR, HANDLE, DWORD); // rbp
  UINT SystemDirectoryW; // eax
  UINT v8; // r14d
  WCHAR *v9; // rax
  WCHAR *v10; // rdi
  __int64 v11; // rax
  __int64 v12; // rcx
  bool v13; // zf
  char *v14; // rcx
  wchar_t v15; // ax
  HMODULE v16; // rax
  NET_IFINDEX (__stdcall *if_nametoindex)(PCSTR); // rax
  struct WSAData WSAData; // [rsp+30h] [rbp-1B8h] BYREF

  if ( (a1 & 2) != 0 )
  {
    if ( WSAStartup(0x202u, &WSAData) != 0 )
      return 2;
    if ( WSAData.wVersion != 514 )
    {
      WSACleanup();
      return 2;
    }
  }
  result = sub_18035B5A0();
  if ( (_DWORD)result == 0 )
  {
    LibraryW = nullptr;
    ModuleHandleW = GetModuleHandleW(L"kernel32");
    v4 = ModuleHandleW;
    if ( ModuleHandleW != nullptr )
    {
      v5 = L"iphlpapi.dll";
      LoadLibraryExW = (HMODULE (__stdcall *)(LPCWSTR, HANDLE, DWORD))GetProcAddress(ModuleHandleW, "LoadLibraryExW");
      if ( wcspbrk(L"iphlpapi.dll", L"\\/") != nullptr )
      {
        if ( LoadLibraryExW != nullptr )
          LibraryW = (HMODULE)((__int64 (__fastcall *)(const wchar_t *, _QWORD, __int64))LoadLibraryExW)(
                                L"iphlpapi.dll",
                                0,
                                8);
        else
          LibraryW = LoadLibraryW(L"iphlpapi.dll");
      }
      else if ( LoadLibraryExW != nullptr && GetProcAddress(v4, "AddDllDirectory") != nullptr )
      {
        LibraryW = (HMODULE)((__int64 (__fastcall *)(const wchar_t *, _QWORD, __int64))LoadLibraryExW)(
                              L"iphlpapi.dll",
                              0,
                              2048);
      }
      else
      {
        SystemDirectoryW = GetSystemDirectoryW(nullptr, 0);
        v8 = SystemDirectoryW;
        if ( SystemDirectoryW != 0 )
        {
          v9 = (WCHAR *)off_1804E4138(2LL * (SystemDirectoryW + 1) + 24);
          v10 = v9;
          if ( v9 != nullptr && GetSystemDirectoryW(v9, v8) != 0 )
          {
            v11 = -1;
            v12 = -1;
            do
              v13 = v10[++v12] == 0;
            while ( !v13 );
            *(_DWORD *)&v10[v12] = 92;
            do
              v13 = v10[++v11] == 0;
            while ( !v13 );
            v14 = (char *)v10 + 2 * v11 - (_QWORD)L"iphlpapi.dll";
            do
            {
              v15 = *v5;
              *(const wchar_t *)((char *)v5 + (_QWORD)v14) = *v5;
              ++v5;
            }
            while ( v15 != 0 );
            if ( LoadLibraryExW != nullptr )
              v16 = (HMODULE)((__int64 (__fastcall *)(WCHAR *, _QWORD, __int64))LoadLibraryExW)(v10, 0, 8);
            else
              v16 = LoadLibraryW(v10);
            LibraryW = v16;
          }
          off_1804E4140(v10);
        }
      }
      qword_1804F0E68 = (__int64)LibraryW;
      if ( LibraryW != nullptr )
      {
        if_nametoindex = (NET_IFINDEX (__stdcall *)(PCSTR))GetProcAddress(LibraryW, "if_nametoindex");
        if ( if_nametoindex != nullptr )
          qword_1804F0E60 = (__int64)if_nametoindex;
      }
    }
    else
    {
      qword_1804F0E68 = 0;
    }
    byte_1804FF080 = (unsigned __int8)sub_18035B140(6, 0, 0, 2, 3) != 0;
    QueryPerformanceFrequency(&Frequency);
    return 0;
  }
  return result;
}
