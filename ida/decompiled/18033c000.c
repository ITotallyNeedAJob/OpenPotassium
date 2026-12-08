__int64 __fastcall sub_18033C000(__int64 a1, __int64 a2)
{
  __int64 v2; // rbx
  _BYTE *v5; // rax
  FILE *v6; // r12
  void **v7; // r13
  int v8; // edi
  char v9; // dl
  int v10; // ecx
  const char *v11; // rdx
  int v12; // r15d
  __int64 v13; // rax
  int v14; // r14d
  int v15; // ebx
  int i; // r14d
  const CHAR *v17; // rcx
  __int64 v18; // r14
  unsigned int v19; // r15d
  void *v20; // r13
  wchar_t *v21; // rbx
  const wchar_t *v22; // rax
  wchar_t *v23; // rax
  wchar_t *v24; // r12
  size_t v25; // r14
  wchar_t *v26; // rax
  wchar_t *v27; // r14
  const WCHAR *v28; // rcx
  __int64 v29; // rax
  __int64 v30; // rax
  unsigned int v31; // r14d
  _BYTE *v32; // rcx
  __int64 v33; // rcx
  const char *v34; // r15
  char *v35; // rdi
  DWORD v36; // eax
  const char *v37; // r9
  const CERT_CONTEXT *CertificateInStore; // rax
  void *v40; // rax
  const char *v41; // r15
  __int64 v42; // r14
  int v43; // r13d
  unsigned int v44; // ebx
  int v45; // r13d
  bool v46; // bl
  size_t v47; // rax
  void *v48; // r12
  __int64 v49; // rax
  WCHAR *v50; // rax
  WCHAR *v51; // rbx
  int v52; // eax
  DWORD v53; // r8d
  DWORD LastError; // eax
  DWORD v55; // eax
  __int64 v56; // rbx
  unsigned int v57; // ebx
  DWORD v58; // ebx
  const char *v59; // rax
  const char *v60; // rdx
  void *pvPara; // [rsp+20h] [rbp-E0h]
  PCCERT_CONTEXT pCertContext; // [rsp+58h] [rbp-A8h] BYREF
  size_t ElementSize; // [rsp+60h] [rbp-A0h]
  LPCWSTR pszString; // [rsp+68h] [rbp-98h]
  void *Buffer; // [rsp+70h] [rbp-90h]
  int v66; // [rsp+78h] [rbp-88h]
  __int64 v67; // [rsp+80h] [rbp-80h]
  HCERTSTORE hCertStore; // [rsp+88h] [rbp-78h]
  __int64 v69; // [rsp+90h] [rbp-70h]
  _DWORD v70[16]; // [rsp+A0h] [rbp-60h] BYREF
  __int128 v71; // [rsp+E0h] [rbp-20h]
  void **v72; // [rsp+F0h] [rbp-10h]
  DWORD pcbBinary; // [rsp+F8h] [rbp-8h] BYREF
  BYTE *v74; // [rsp+100h] [rbp+0h]
  CRYPT_DATA_BLOB pPFX; // [rsp+108h] [rbp+8h] BYREF
  int v76; // [rsp+118h] [rbp+18h] BYREF
  __int128 v77; // [rsp+120h] [rbp+20h]
  __int128 v78; // [rsp+130h] [rbp+30h]
  __int64 v79; // [rsp+140h] [rbp+40h]
  BYTE pbBinary[8]; // [rsp+148h] [rbp+48h] BYREF
  __int64 v81; // [rsp+150h] [rbp+50h]
  int v82; // [rsp+158h] [rbp+58h]
  int v83; // [rsp+15Ch] [rbp+5Ch]
  int *v84; // [rsp+160h] [rbp+60h]
  __int64 v85; // [rsp+168h] [rbp+68h]
  _BYTE v86[256]; // [rsp+170h] [rbp+70h] BYREF

  v2 = *(_QWORD *)(a1 + 16);
  v69 = ((__int64 (*)(void))sub_180314D60)();
  v5 = (_BYTE *)sub_180314D40(a1, a2);
  pCertContext = nullptr;
  v6 = nullptr;
  v7 = *(void ***)(v2 + 64);
  v8 = 0;
  v72 = v7;
  if ( *(_BYTE *)(v69 + 105) != 0 )
  {
    v9 = *((_BYTE *)v7 + 108);
    if ( v5[180] != 0 )
    {
      v10 = 6152;
      if ( v9 == 0 )
        v10 = 6176;
    }
    else if ( v5[182] != 0 )
    {
      v10 = 6664;
      if ( v9 == 0 )
        v10 = 6688;
    }
    else
    {
      v10 = 520;
      if ( v9 == 0 )
        v10 = 544;
    }
  }
  else
  {
    v10 = 6152;
  }
  v11 = "schannel: disabled automatic use of client certificate";
  v12 = v10 | 4;
  if ( *(_BYTE *)(v69 + 106) != 0 )
    v12 = v10;
  if ( v5[184] != 0 )
    v11 = "schannel: enabled automatic use of client certificate";
  else
    v12 |= 0x10u;
  v66 = v12;
  sub_18031D1C0(a2, v11);
  switch ( *(_BYTE *)(v69 + 104) )
  {
    case 0:
    case 1:
    case 4:
    case 5:
    case 6:
    case 7:
      v13 = sub_180314D60(a1);
      v14 = *(_DWORD *)(v13 + 100);
      v15 = *(unsigned __int8 *)(v13 + 104);
      if ( (v14 & 0xFFFEFFFF) == 0 )
      {
        v14 = 393216;
        if ( (unsigned __int8)sub_18035B140(10, 0, 20348, 2, 3) != 0 )
          v14 = 458752;
      }
      for ( i = v14 >> 16; v15 <= i; ++v15 )
      {
        switch ( v15 )
        {
          case 4:
            v8 |= 0x80u;
            break;
          case 5:
            v8 |= 0x200u;
            break;
          case 6:
            v8 |= 0x800u;
            break;
          case 7:
            if ( (unsigned __int8)sub_18035B140(10, 0, 20348, 2, 3) == 0 )
            {
              v60 = "schannel: TLS 1.3 not supported on Windows prior to 11";
              goto LABEL_157;
            }
            v8 |= 0x2000u;
            break;
          default:
            break;
        }
      }
      v17 = *(const CHAR **)(a2 + 1280);
      if ( v17 == nullptr && *(_QWORD *)(a2 + 1320) == 0 )
        goto LABEL_89;
      v18 = *(_QWORD *)(a2 + 1320);
      pszString = nullptr;
      v19 = 0;
      hCertStore = nullptr;
      v20 = nullptr;
      Buffer = nullptr;
      v21 = nullptr;
      ElementSize = 0;
      v67 = v18;
      if ( v18 != 0 )
      {
        Buffer = *(void **)v18;
        ElementSize = *(_QWORD *)(v18 + 8);
        goto LABEL_68;
      }
      v22 = (const wchar_t *)sub_180336680(v17);
      v21 = (wchar_t *)v22;
      if ( v22 == nullptr )
        return 27;
      v23 = wcschr(v22, 0x5Cu);
      v24 = v23;
      if ( v23 == nullptr )
        goto LABEL_64;
      v25 = v23 - v21;
      if ( wcsncmp(v21, L"CurrentUser", v25) == 0 )
      {
        v19 = 0x10000;
      }
      else if ( wcsncmp(v21, L"LocalMachine", v25) == 0 )
      {
        v19 = 0x20000;
      }
      else if ( wcsncmp(v21, L"CurrentService", v25) == 0 )
      {
        v19 = 0x40000;
      }
      else if ( wcsncmp(v21, L"Services", v25) == 0 )
      {
        v19 = 327680;
      }
      else if ( wcsncmp(v21, L"Users", v25) == 0 )
      {
        v19 = 393216;
      }
      else if ( wcsncmp(v21, L"CurrentUserGroupPolicy", v25) == 0 )
      {
        v19 = 458752;
      }
      else if ( wcsncmp(v21, L"LocalMachineGroupPolicy", v25) == 0 )
      {
        v19 = 0x80000;
      }
      else
      {
        if ( wcsncmp(v21, L"LocalMachineEnterprise", v25) != 0 )
        {
LABEL_64:
          v31 = 58;
LABEL_65:
          v32 = *(_BYTE **)(a2 + 1280);
          if ( *v32 == 0 || (v6 = (FILE *)sub_1803367E0(v32, "rb")) == nullptr )
          {
            sub_18031D0E0(
              a2,
              "schannel: Failed to get certificate location or file for %s",
              *(const char **)(a2 + 1280));
            free(v21);
            return v31;
          }
          v18 = v67;
LABEL_68:
          v33 = *(_QWORD *)(a2 + 1392);
          if ( v33 != 0 && (unsigned int)sub_180325280(v33, "P12") == 0 )
          {
            v34 = "(memory blob)";
            if ( v18 == 0 )
              v34 = *(const char **)(a2 + 1280);
            sub_18031D0E0(a2, "schannel: certificate format compatibility error  for %s", v34);
            goto LABEL_80;
          }
          if ( v6 == nullptr && v18 == 0 )
            goto LABEL_75;
          v41 = "(memory blob)";
          v42 = 0;
          v43 = 0;
          if ( v67 == 0 )
            v41 = *(const char **)(a2 + 1280);
          if ( v21 != nullptr )
            free(v21);
          if ( v6 == nullptr )
          {
LABEL_108:
            v48 = Buffer;
            pPFX.cbData = ElementSize;
            v49 = *(_QWORD *)(a2 + 1424);
            pPFX.pbData = (BYTE *)Buffer;
            if ( v49 != 0 )
            {
              v42 = -1;
              do
                ++v42;
              while ( *(_BYTE *)(v49 + v42) != 0 );
            }
            v50 = (WCHAR *)off_1804E4138(2 * v42 + 2);
            v51 = v50;
            if ( v50 != nullptr )
            {
              if ( v42 != 0 && (v43 = MultiByteToWideChar(0xFDE9u, 8u, *(LPCCH *)(a2 + 1424), v42, v50, v42 + 1)) < 0
                || v43 > (int)v42 )
              {
                *v51 = 0;
              }
              else
              {
                v51[v43] = 0;
              }
              if ( byte_1804FF080 != 0 )
                v53 = 0x8000;
              else
                v53 = 0;
              hCertStore = PFXImportCertStore(&pPFX, v51, v53);
              off_1804E4140(v51);
            }
            if ( v67 == 0 )
              off_1804E4140(v48);
            v6 = (FILE *)hCertStore;
            if ( hCertStore == nullptr )
            {
              LastError = GetLastError();
              if ( LastError == 86 )
              {
                sub_18031D0E0(a2, "schannel: Failed to import cert file %s, password is bad", v41);
                return 58;
              }
              sub_18031D0E0(a2, "schannel: Failed to import cert file %s, last error is 0x%lx", v41, LastError);
              return 58;
            }
            pCertContext = CertFindCertificateInStore(hCertStore, 0x10001u, 0, 0, nullptr, nullptr);
            if ( pCertContext == nullptr )
            {
              v55 = GetLastError();
              sub_18031D0E0(a2, "schannel: Failed to get certificate from file %s, last error is 0x%lx", v41, v55);
LABEL_136:
              CertCloseStore(v6, 0);
              return 58;
            }
            goto LABEL_88;
          }
          v44 = 0;
          v45 = fseek(v6, 0, 2);
          if ( v45 != 0 || ((v44 = ftell(v6)) & 0x80000000) == 0 )
          {
            v47 = v44;
            ElementSize = v44;
            if ( v45 != 0 )
            {
              v46 = false;
              goto LABEL_104;
            }
            v52 = fseek(v6, 0, 0);
            v46 = v52 == 0;
            if ( v52 == 0 )
              Buffer = off_1804E4138(ElementSize + 1);
          }
          else
          {
            v46 = false;
          }
          v47 = ElementSize;
LABEL_104:
          if ( Buffer != nullptr && (unsigned int)fread(Buffer, v47, 1u, v6) == 1 )
          {
            fclose(v6);
            if ( v46 )
            {
              v43 = 0;
              goto LABEL_108;
            }
          }
          else
          {
            fclose(v6);
          }
          sub_18031D0E0(a2, "schannel: Failed to read cert file %s", *(const char **)(a2 + 1280));
          off_1804E4140(Buffer);
          return 58;
        }
        v19 = 589824;
      }
      v26 = wcschr(v24 + 1, 0x5Cu);
      v27 = v26;
      if ( v26 == nullptr )
        goto LABEL_64;
      v28 = v26 + 1;
      v29 = -1;
      pszString = v28;
      do
        ++v29;
      while ( v28[v29] != 0 );
      if ( v29 != 40 )
        goto LABEL_64;
      *v27 = 0;
      v30 = off_1804E4160(v24 + 1);
      *v27 = 92;
      v20 = (void *)v30;
      if ( v30 == 0 )
      {
        v31 = 27;
        goto LABEL_65;
      }
LABEL_75:
      v6 = (FILE *)CertOpenStore((LPCSTR)0xA, 0, 0, v19 | 0x4000, v20);
      if ( v6 == nullptr )
      {
        v35 = (char *)sub_180336730((LPCWCH)v20);
        v36 = GetLastError();
        v37 = "(unknown)";
        LODWORD(pvPara) = v36;
        if ( v35 != nullptr )
          v37 = v35;
        sub_18031D0E0(a2, "schannel: Failed to open cert store %lx %s, last error is 0x%lx", v19, v37, pvPara);
        off_1804E4140(v20);
        if ( v35 != nullptr )
          free(v35);
LABEL_80:
        if ( v21 != nullptr )
        {
          free(v21);
          return 58;
        }
        return 58;
      }
      off_1804E4140(v20);
      v74 = pbBinary;
      pcbBinary = 20;
      if ( !CryptStringToBinaryW(pszString, 0x28u, 4u, pbBinary, &pcbBinary, nullptr, nullptr) )
      {
        if ( v21 != nullptr )
          free(v21);
        goto LABEL_136;
      }
      CertificateInStore = CertFindCertificateInStore(v6, 0x10001u, 0, 0x10000u, &pcbBinary, nullptr);
      pCertContext = CertificateInStore;
      if ( v21 != nullptr )
      {
        free(v21);
        CertificateInStore = pCertContext;
      }
      if ( CertificateInStore == nullptr )
        goto LABEL_136;
LABEL_88:
      v12 = v66;
      v7 = v72;
LABEL_89:
      v40 = off_1804E4158(1u, 0x30u);
      *v7 = v40;
      if ( v40 == nullptr )
      {
        sub_18031D0E0(a2, "schannel: unable to allocate memory");
        if ( pCertContext != nullptr )
          CertFreeCertificateContext(pCertContext);
        if ( v6 != nullptr )
          CertCloseStore(v6, 0);
        return 27;
      }
      *((_DWORD *)v40 + 10) = 1;
      *((_QWORD *)*v7 + 4) = v6;
      if ( *(_QWORD *)(v69 + 32) != 0 || (unsigned __int8)sub_18035B140(10, 0, 17763, 2, 3) == 0 )
      {
        v56 = *(_QWORD *)(v69 + 32);
        memset(v70, 0, sizeof(v70));
        v70[0] = 4;
        v70[14] = v8;
        v71 = 0;
        DWORD2(v71) = v12;
        if ( v56 != 0 )
        {
          if ( (v8 & 0x2000) != 0 )
            sub_18031D1C0(
              a2,
              "schannel: WARNING: This version of Schannel negotiates a less-secure TLS version than TLS 1.3 because the "
              "user set an algorithm cipher list.");
          v57 = sub_18033D9C0(v70, v56, v86);
          if ( v57 != 0 )
          {
            sub_18031D0E0(a2, "schannel: Failed setting algorithm cipher list");
            return v57;
          }
        }
        else
        {
          DWORD2(v71) = v12 | 0x400000;
        }
        if ( pCertContext != nullptr )
        {
          v70[1] = 1;
          *(_QWORD *)&v70[2] = &pCertContext;
        }
      }
      else
      {
        *(_QWORD *)&v70[14] = 1;
        memset(&v70[1], 0, 48);
        v79 = 0;
        v84 = &v76;
        *(_QWORD *)&v71 = pbBinary;
        *(_QWORD *)pbBinary = 0;
        v81 = 0;
        v85 = 0;
        v76 = 0;
        v77 = 0;
        v83 = 0;
        v78 = 0;
        v70[0] = 5;
        v70[13] = v12 | 0x400000;
        v82 = ~v8;
        if ( pCertContext != nullptr )
        {
          v70[2] = 1;
          *(_QWORD *)&v70[4] = &pCertContext;
        }
      }
      v58 = (*(__int64 (__fastcall **)(_QWORD, const wchar_t *, __int64, _QWORD, _DWORD *, _QWORD, _QWORD, void *, __int64))(qword_1804F0E88 + 24))(
              0,
              L"Microsoft Unified Security Protocol Provider",
              2,
              0,
              v70,
              0,
              0,
              *v7,
              (__int64)*v7 + 16);
      if ( pCertContext != nullptr )
        CertFreeCertificateContext(pCertContext);
      if ( v58 != 0 )
      {
        v59 = (const char *)sub_1803013A0(v58);
        sub_18031D0E0(a2, "schannel: AcquireCredentialsHandle failed: %s", v59);
        off_1804E4140(*v7);
        *v7 = nullptr;
        switch ( v58 )
        {
          case 0x80090300:
            return 27;
          default:
            return 35;
        }
      }
      return 0;
    case 2:
    case 3:
      sub_18031D0E0(a2, "SSL versions not supported");
      return 4;
    default:
      v60 = "Unrecognized parameter passed via CURLOPT_SSLVERSION";
LABEL_157:
      sub_18031D0E0(a2, v60);
      return 35;
  }
}
