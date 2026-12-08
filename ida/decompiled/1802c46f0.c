UINT sub_1802C46F0()
{
  UINT result; // eax
  __int64 v1; // rdi
  struct tagRAWINPUTDEVICE *v2; // rbx
  PRAWINPUTDEVICE v3; // rbx
  PRAWINPUTDEVICE v4; // r9
  __int64 v5; // rcx
  USHORT usUsage; // r13
  void *v7; // rdi
  signed __int64 v8; // rsi
  signed __int64 v9; // rax
  unsigned __int64 v10; // rcx
  unsigned __int64 v11; // rdx
  unsigned __int64 v12; // r15
  char *v13; // r14
  unsigned __int64 v14; // rsi
  const void *v15; // rdx
  char *v16; // rcx
  char *v17; // r8
  PCRAWINPUTDEVICE v18; // rcx
  void *v19; // rdi
  signed __int64 v20; // r14
  signed __int64 v21; // rax
  unsigned __int64 v22; // r12
  unsigned __int64 v23; // rcx
  unsigned __int64 v24; // rdx
  unsigned __int64 v25; // rsi
  char *v26; // r15
  unsigned __int64 v27; // r14
  const void *v28; // rdx
  char *v29; // rcx
  char *v30; // r8
  __int64 v31; // rcx
  PRAWINPUTDEVICE v32; // [rsp+20h] [rbp-59h]
  signed __int64 v33; // [rsp+28h] [rbp-51h]
  unsigned int puiNumDevices; // [rsp+30h] [rbp-49h] BYREF
  void *Src[2]; // [rsp+38h] [rbp-41h] BYREF
  void *v36; // [rsp+48h] [rbp-31h]
  void *v37[2]; // [rsp+50h] [rbp-29h] BYREF
  void *v38; // [rsp+60h] [rbp-19h]
  PRAWINPUTDEVICE pRawInputDevices[2]; // [rsp+68h] [rbp-11h] BYREF
  struct tagRAWINPUTDEVICE *v40; // [rsp+78h] [rbp-1h]

  puiNumDevices = 0;
  result = GetRegisteredRawInputDevices(nullptr, &puiNumDevices, 0x10u);
  if ( result != -1 )
  {
    result = puiNumDevices;
    if ( puiNumDevices != 0 )
    {
      *(__m128i *)pRawInputDevices = 0;
      v40 = nullptr;
      v1 = puiNumDevices;
      pRawInputDevices[0] = (PRAWINPUTDEVICE)sub_180096870(v1 * 16);
      v2 = &pRawInputDevices[0][v1];
      v40 = &pRawInputDevices[0][v1];
      memset(pRawInputDevices[0], 0, v1 * 16);
      pRawInputDevices[1] = v2;
      if ( GetRegisteredRawInputDevices(pRawInputDevices[0], &puiNumDevices, 0x10u) != -1 )
      {
        sub_180185870(pRawInputDevices, puiNumDevices);
        *(__m128i *)Src = 0;
        v36 = nullptr;
        *(__m128i *)v37 = 0;
        v38 = nullptr;
        v3 = pRawInputDevices[0];
        v4 = pRawInputDevices[1];
        v32 = pRawInputDevices[1];
        if ( pRawInputDevices[0] != pRawInputDevices[1] )
        {
          v5 = 65534;
          do
          {
            if ( v3->usUsagePage == 1 )
            {
              usUsage = v3->usUsage;
              if ( ((usUsage - 2) & 0xFFFB) == 0 )
              {
                v7 = Src[1];
                if ( Src[1] == v36 )
                {
                  v8 = (char *)Src[1] - (char *)Src[0];
                  v9 = ((char *)Src[1] - (char *)Src[0]) >> 4;
                  if ( v9 == 0xFFFFFFFFFFFFFFFLL )
                    goto LABEL_44;
                  v33 = v9 + 1;
                  v10 = (signed __int64)((__int64)v36 - (unsigned __int64)Src[0]) >> 4;
                  v11 = v10 >> 1;
                  if ( v10 <= 0xFFFFFFFFFFFFFFFLL - (v10 >> 1) )
                  {
                    v12 = v9 + 1;
                    if ( v11 + v10 >= v9 + 1 )
                      v12 = v11 + v10;
                    if ( v12 > 0xFFFFFFFFFFFFFFFLL )
LABEL_45:
                      sub_180093910();
                  }
                  else
                  {
                    v12 = 0xFFFFFFFFFFFFFFFLL;
                  }
                  v13 = (char *)sub_180096870(16 * v12);
                  v14 = v8 & 0xFFFFFFFFFFFFFFF0uLL;
                  *(_WORD *)&v13[v14] = 1;
                  *(_WORD *)&v13[v14 + 2] = usUsage;
                  *(_DWORD *)&v13[v14 + 4] = 1;
                  *(_QWORD *)&v13[v14 + 8] = 0;
                  v15 = Src[0];
                  v16 = v13;
                  if ( v7 == Src[1] )
                  {
                    v17 = (char *)((char *)Src[1] - (char *)Src[0]);
                  }
                  else
                  {
                    memcpy(v13, Src[0], (size_t)v7 - (unsigned __int64)Src[0]);
                    v17 = (char *)((char *)Src[1] - (char *)v7);
                    v16 = &v13[v14 + 16];
                    v15 = v7;
                  }
                  memcpy(v16, v15, (size_t)v17);
                  sub_180188140(Src, v13, v33, v12);
                  v4 = v32;
                }
                else
                {
                  *(_WORD *)Src[1] = 1;
                  *((_WORD *)v7 + 1) = usUsage;
                  *((_DWORD *)v7 + 1) = 1;
                  *((_QWORD *)v7 + 1) = 0;
                  Src[1] = (char *)Src[1] + 16;
                }
                v18 = ::pRawInputDevices;
                if ( ::pRawInputDevices == qword_1804F6BC8 )
                {
LABEL_24:
                  v19 = v37[1];
                  v5 = (__int64)v38;
                  if ( v37[1] == v38 )
                  {
                    v20 = (char *)v37[1] - (char *)v37[0];
                    v21 = ((char *)v37[1] - (char *)v37[0]) >> 4;
                    if ( v21 == 0xFFFFFFFFFFFFFFFLL )
LABEL_44:
                      sub_18010F400(v5);
                    v22 = v21 + 1;
                    v23 = (signed __int64)((__int64)v38 - (unsigned __int64)v37[0]) >> 4;
                    v24 = v23 >> 1;
                    if ( v23 <= 0xFFFFFFFFFFFFFFFLL - (v23 >> 1) )
                    {
                      v25 = v21 + 1;
                      if ( v24 + v23 >= v22 )
                        v25 = v24 + v23;
                      if ( v25 > 0xFFFFFFFFFFFFFFFLL )
                        goto LABEL_45;
                    }
                    else
                    {
                      v25 = 0xFFFFFFFFFFFFFFFLL;
                    }
                    v26 = (char *)sub_180096870(16 * v25);
                    v27 = v20 & 0xFFFFFFFFFFFFFFF0uLL;
                    *(struct tagRAWINPUTDEVICE *)&v26[v27] = *v3;
                    v28 = v37[0];
                    v29 = v26;
                    if ( v19 == v37[1] )
                    {
                      v30 = (char *)((char *)v37[1] - (char *)v37[0]);
                    }
                    else
                    {
                      memcpy(v26, v37[0], (size_t)v19 - (unsigned __int64)v37[0]);
                      v30 = (char *)((char *)v37[1] - (char *)v19);
                      v29 = &v26[v27 + 16];
                      v28 = v19;
                    }
                    memcpy(v29, v28, (size_t)v30);
                    sub_180188140(v37, v26, v22, v25);
                    v4 = v32;
                  }
                  else
                  {
                    *(struct tagRAWINPUTDEVICE *)v37[1] = *v3;
                    v37[1] = (char *)v37[1] + 16;
                  }
                }
                else
                {
                  while ( v18->usUsagePage != v3->usUsagePage || v18->usUsage != v3->usUsage )
                  {
                    if ( ++v18 == qword_1804F6BC8 )
                      goto LABEL_24;
                  }
                }
                v5 = 65534;
              }
            }
            ++v3;
          }
          while ( v3 != v4 );
          if ( Src[0] != Src[1]
            && RegisterRawInputDevices((PCRAWINPUTDEVICE)Src[0], ((char *)Src[1] - (char *)Src[0]) >> 4, 0x10u) )
          {
            sub_1802C6710(v31, qword_1804F6BC8, v37[0], ((char *)v37[1] - (char *)v37[0]) >> 4);
          }
        }
        sub_1801570E0(v37);
        sub_1801570E0(Src);
      }
      return sub_1801570E0(pRawInputDevices);
    }
  }
  return result;
}
