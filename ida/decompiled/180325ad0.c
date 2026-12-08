__int64 __fastcall sub_180325AD0(__int64 a1, __int64 a2, const char *a3, __int64 a4, __int64 a5, _DWORD *a6)
{
  __int64 v6; // rbx
  __int64 v11; // r8
  __int64 v12; // r13
  __int64 v13; // r15
  unsigned int Error; // eax
  unsigned int v15; // ebx
  const char *v16; // rax
  __int128 v17; // xmm0
  int vOutBuffer; // [rsp+50h] [rbp-198h] BYREF
  DWORD cbBytesReturned[3]; // [rsp+54h] [rbp-194h] BYREF
  __int128 v21; // [rsp+60h] [rbp-188h] BYREF
  __int128 v22; // [rsp+70h] [rbp-178h] BYREF
  __int128 v23; // [rsp+80h] [rbp-168h]
  _BYTE v24[256]; // [rsp+90h] [rbp-158h] BYREF

  v6 = *(_QWORD *)(a1 + 16);
  *a6 = 0;
  v11 = *(_QWORD *)(a1 + 24) + 8LL * *(int *)(a1 + 32);
  v12 = *(_QWORD *)(v11 + 576);
  *(_QWORD *)(v11 + 576) = *(_QWORD *)(v6 + 152);
  v13 = send(*(_QWORD *)(v6 + 152), a3, a4, 0);
  if ( v13 == -1 )
  {
    Error = WSAGetLastError();
    v15 = Error;
    if ( Error == 10035 )
    {
      *a6 = 81;
    }
    else
    {
      v16 = (const char *)sub_180301B20(Error, v24, 256);
      sub_18031D0E0(a2, "Send failure: %s", v16);
      *(_DWORD *)(a2 + 3180) = v15;
      *a6 = 55;
    }
  }
  else if ( *a6 == 0 )
  {
    v23 = *(_OWORD *)sub_180329F00(&v21);
    v17 = *(_OWORD *)(v6 + 312);
    v21 = v23;
    v22 = v17;
    if ( sub_180329F90(&v21, &v22) > 1000 )
    {
      if ( WSAIoctl(*(_QWORD *)(v6 + 152), 0x4004747Bu, nullptr, 0, &vOutBuffer, 4u, cbBytesReturned, nullptr, nullptr) == 0
        && vOutBuffer != *(_DWORD *)(v6 + 328)
        && setsockopt(*(_QWORD *)(v6 + 152), 0xFFFF, 4097, (const char *)&vOutBuffer, 4) == 0 )
      {
        *(_DWORD *)(v6 + 328) = vOutBuffer;
      }
      *(_OWORD *)(v6 + 312) = v23;
    }
  }
  sub_18031D220(a2, a1, "send(len=%zu) -> %d, err=%d", a4, v13, *a6);
  *(_QWORD *)(*(_QWORD *)(a1 + 24) + 8LL * *(int *)(a1 + 32) + 576) = v12;
  return v13;
}
