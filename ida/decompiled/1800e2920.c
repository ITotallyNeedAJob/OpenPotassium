char __fastcall sub_1800E2920(char *Str, UINT *a2)
{
  int v4; // esi
  bool v5; // bp
  char *v6; // rdi
  const char *v7; // rax
  int v8; // ebx
  char v9; // di
  UINT v10; // eax
  char Destination[16]; // [rsp+28h] [rbp-50h] BYREF
  __int128 v13; // [rsp+38h] [rbp-40h]

  v4 = sub_180098380(
         Str,
         0,
         *(unsigned int *)(*(_QWORD *)(*((_QWORD *)hData + 661) + 320LL)
                         + 4LL * *(int *)(*((_QWORD *)hData + 661) + 312LL)
                         - 4));
  v5 = dword_1804F6C18 == v4;
  *(_OWORD *)Destination = 0;
  v13 = 0;
  if ( dword_1804F6C18 == v4 )
  {
    v6 = "...";
  }
  else
  {
    v6 = "None";
    if ( *a2 != 0 )
    {
      v7 = (const char *)sub_1800E22E0(*a2);
      if ( v7 != nullptr && *v7 != 0 )
      {
        strcpy_s(Destination, 0x20u, v7);
        v6 = Destination;
      }
    }
  }
  v8 = 1;
  sub_1800E19E0(Str, 0);
  sub_1800AC5B0();
  if ( (unsigned __int8)sub_1800E35B0((__int64)v6) != 0 )
    dword_1804F6C18 = v4;
  v9 = sub_18009DCC0(0);
  if ( !v5 )
    return 0;
  if ( GetAsyncKeyState(1) >= 0 )
  {
    if ( GetAsyncKeyState(2) >= 0 )
    {
      if ( GetAsyncKeyState(4) >= 0 )
      {
        if ( GetAsyncKeyState(5) >= 0 )
        {
          if ( GetAsyncKeyState(6) >= 0 )
          {
            while ( GetAsyncKeyState(v8) >= 0 )
            {
              if ( ++v8 >= 256 )
              {
                if ( (unsigned __int8)sub_1800AA420(0, 0, 0) != 0 && v9 == 0 )
                  dword_1804F6C18 = 0;
                return 0;
              }
            }
          }
          else
          {
            v8 = 6;
          }
        }
        else
        {
          v8 = 5;
        }
      }
      else
      {
        v8 = 4;
      }
    }
    else
    {
      v8 = 2;
    }
  }
  v10 = 0;
  if ( v8 != 27 )
    v10 = v8;
  *a2 = v10;
  dword_1804F6C18 = 0;
  return 1;
}
