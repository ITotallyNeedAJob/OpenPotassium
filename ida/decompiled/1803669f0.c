char __fastcall sub_1803669F0(_QWORD *a1, BYTE *a2, _BYTE *a3)
{
  unsigned __int8 v6; // dl
  unsigned __int8 v7; // r8
  unsigned __int8 v8; // cl
  char v9; // al
  unsigned __int8 v10; // dl
  char v11; // al
  unsigned __int8 v12; // cl
  char v13; // al
  unsigned __int8 v14; // cl
  HCRYPTKEY v16; // rcx
  DWORD pdwDataLen; // [rsp+40h] [rbp-40h] BYREF
  HCRYPTPROV phProv; // [rsp+48h] [rbp-38h] BYREF
  HCRYPTKEY hKey; // [rsp+50h] [rbp-30h] BYREF
  BYTE pbData[4]; // [rsp+58h] [rbp-28h] BYREF
  int v21; // [rsp+5Ch] [rbp-24h]
  int v22; // [rsp+60h] [rbp-20h]
  _BYTE v23[12]; // [rsp+64h] [rbp-1Ch] BYREF

  pdwDataLen = 8;
  if ( !CryptAcquireContextW(&phProv, nullptr, nullptr, 1u, 0xF0000040) )
    return 0;
  v6 = a3[1];
  v7 = a3[5];
  v23[0] = *a3;
  v8 = a3[2];
  v23[1] = (v23[0] << 7) | (v6 >> 1);
  v9 = (v6 << 6) | (v8 >> 2);
  v10 = a3[3];
  v23[2] = v9;
  v11 = (32 * v8) | (v10 >> 3);
  v12 = a3[4];
  v23[3] = v11;
  v23[4] = (16 * v10) | (v12 >> 4);
  v13 = (8 * v12) | (v7 >> 5);
  v14 = a3[6];
  v23[5] = v13;
  v23[7] = 2 * v14;
  v23[6] = (4 * v7) | (v14 >> 6);
  *(_DWORD *)pbData = 520;
  v21 = 26113;
  v22 = 8;
  sub_180368990(v23, 8);
  if ( !CryptImportKey(phProv, pbData, 0x14u, 0, 0, &hKey) )
  {
    CryptReleaseContext(phProv, 0);
    return 0;
  }
  v16 = hKey;
  *(_QWORD *)a2 = *a1;
  CryptEncrypt(v16, 0, false, 0, a2, &pdwDataLen, pdwDataLen);
  CryptDestroyKey(hKey);
  CryptReleaseContext(phProv, 0);
  return 1;
}
