__int64 __fastcall sub_180289670(LPCSTR *a1)
{
  int v2; // eax
  __int64 (__fastcall **v4)(); // [rsp+20h] [rbp-48h] BYREF
  int v5; // [rsp+28h] [rbp-40h]
  __int64 (__fastcall ***v6)(); // [rsp+58h] [rbp-10h]

  v2 = MessageBoxA(nullptr, a1[2], a1[3], *((_DWORD *)a1 + 8));
  if ( a1[5] == (LPCSTR)qword_1804F3C00 )
  {
    v4 = off_18048E018;
    v5 = v2;
    v6 = &v4;
    ((void (__fastcall *)(__int64 (__fastcall **)(), __int64 (__fastcall ***)(), LPCSTR, _QWORD))sub_1802CEA60)(
      off_18048E018,
      &v4,
      *a1,
      *((unsigned int *)a1 + 2));
  }
  Cnd_do_broadcast_at_thread_exit();
  j_j_free_0_0(a1);
  return 0;
}
