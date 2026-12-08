int __fastcall sub_1800D6ED0(__int64 a1, __int64 a2)
{
  __int64 v2; // rsi
  BOOL CursorPos; // r14d
  HWND ForegroundWindow; // rax
  HWND v7; // rdi
  HWND *v8; // rcx
  HWND *v9; // rdx
  int v10; // edx
  HWND v11; // r8
  HWND *v12; // rdx
  __int64 v13; // rcx
  HWND *v14; // r9
  __int64 v15; // r9
  _DWORD *v16; // rbx
  int v17; // r11d
  unsigned int v18; // ecx
  HWND *v19; // rdi
  __int64 v20; // r10
  __int64 v21; // r8
  int v22; // r8d
  int v23; // ecx
  int v24; // eax
  bool v25; // zf
  _DWORD v27[7]; // [rsp+20h] [rbp-58h]
  struct tagPOINT Point; // [rsp+40h] [rbp-38h] BYREF
  struct tagPOINT v29; // [rsp+48h] [rbp-30h] BYREF

  v2 = *(_QWORD *)(a1 + 160);
  CursorPos = GetCursorPos(&Point);
  ForegroundWindow = GetForegroundWindow();
  v7 = ForegroundWindow;
  if ( ForegroundWindow == nullptr )
    goto LABEL_7;
  if ( ForegroundWindow != *(HWND *)v2 )
  {
    LODWORD(ForegroundWindow) = IsChild(ForegroundWindow, *(HWND *)v2);
    if ( (_DWORD)ForegroundWindow == 0 )
    {
      v8 = *(HWND **)(a2 + 288);
      ForegroundWindow = (HWND)(8LL * *(int *)(a2 + 280));
      v9 = (HWND *)((char *)v8 + (_QWORD)ForegroundWindow);
      if ( ForegroundWindow == nullptr )
        goto LABEL_7;
      while ( 1 )
      {
        ForegroundWindow = *v8;
        if ( *((HWND *)*v8 + 9) == v7 )
          break;
        if ( ++v8 == v9 )
          goto LABEL_7;
      }
      if ( ForegroundWindow == nullptr )
        goto LABEL_7;
    }
  }
  if ( *(_BYTE *)(a1 + 187) != 0 )
  {
    v25 = (*(_DWORD *)a1 & 0x400) == 0;
    v29 = (struct tagPOINT)_mm_cvttps_epi32((__m128)*(unsigned __int64 *)(a1 + 232)).m128i_u64[0];
    if ( v25 )
      ClientToScreen(v7, &v29);
    LODWORD(ForegroundWindow) = SetCursorPos(v29.x, v29.y);
    if ( *(_BYTE *)(a1 + 187) != 0 )
      goto LABEL_7;
  }
  if ( *(_DWORD *)(v2 + 16) == 0 && CursorPos )
  {
    v25 = (*(_DWORD *)a1 & 0x400) == 0;
    v29 = Point;
    if ( v25 )
      ScreenToClient(*(HWND *)v2, &v29);
    sub_180097960(a1);
  }
  else
  {
LABEL_7:
    v10 = 0;
    if ( !CursorPos )
      goto LABEL_13;
  }
  ForegroundWindow = WindowFromPoint(Point);
  v10 = 0;
  v11 = ForegroundWindow;
  if ( ForegroundWindow != nullptr )
  {
    v12 = *(HWND **)(a2 + 288);
    v13 = *(int *)(a2 + 280);
    v14 = &v12[v13];
    if ( v13 != 0 )
    {
      while ( 1 )
      {
        ForegroundWindow = *v12;
        if ( *((HWND *)*v12 + 9) == v11 )
          break;
        if ( ++v12 == v14 )
          goto LABEL_12;
      }
      v10 = 0;
      if ( ForegroundWindow != nullptr )
        v10 = *(_DWORD *)ForegroundWindow;
    }
    else
    {
LABEL_12:
      v10 = 0;
    }
  }
LABEL_13:
  if ( *(_BYTE *)(a1 + 2985) != 0 )
  {
    v15 = *(_QWORD *)(a1 + 224);
    v16 = (_DWORD *)(v15 + 5152);
    v17 = *(_DWORD *)(v15 + 5152);
    v18 = v17 - 1;
    if ( v17 - 1 < 0 )
    {
LABEL_18:
      LODWORD(ForegroundWindow) = *(_DWORD *)(v15 + 268);
      v19 = (HWND *)(v15 + 5160);
    }
    else
    {
      v19 = (HWND *)(v15 + 5160);
      v20 = *(_QWORD *)(v15 + 5160);
      while ( 1 )
      {
        v21 = 28LL * v18;
        if ( *(_DWORD *)(v21 + v20) == 4 )
          break;
        if ( (--v18 & 0x80000000) != 0 )
          goto LABEL_18;
      }
      LODWORD(ForegroundWindow) = *(_DWORD *)(v21 + v20 + 12);
    }
    if ( (_DWORD)ForegroundWindow != v10 )
    {
      v22 = *(_DWORD *)(v15 + 5156);
      *(_QWORD *)&v27[1] = 1;
      *(_QWORD *)&v27[4] = 0;
      v27[6] = 0;
      v27[0] = 4;
      v27[3] = v10;
      if ( v17 == v22 )
      {
        v23 = v17 + 1;
        if ( v22 != 0 )
          v24 = v22 + v22 / 2;
        else
          v24 = 8;
        if ( v24 > v23 )
          v23 = v24;
        sub_1800C3880(v15 + 5152, (unsigned int)v23);
      }
      ForegroundWindow = *v19;
      qmemcpy(*v19 + 7 * (*v16)++, v27, 28);
    }
  }
  return (int)ForegroundWindow;
}
