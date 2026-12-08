__int64 sub_1801FBD50()
{
  __int64 v0; // rsi
  int i; // edx
  DWORD v7; // ecx
  int v8; // edx
  DWORD j; // edi
  int v10; // ecx
  int v11; // ebx
  int v12; // edx
  size_t v13; // rax
  __int64 v14; // rdx
  size_t v15; // rax
  const WCHAR *v16; // r8
  LSTATUS ValueW; // ebx
  size_t v18; // rax
  __int64 v19; // rax
  unsigned __int64 v20; // rdi
  unsigned __int64 v21; // r8
  unsigned __int64 v22; // r9
  WCHAR *v23; // r10
  WCHAR *v24; // rax
  int v25; // ecx
  int v26; // ebx
  int v27; // edx
  size_t v28; // rax
  __int64 v29; // rdx
  size_t v30; // rax
  WCHAR *v31; // r8
  LSTATUS v32; // ebx
  size_t v33; // rax
  __int64 v34; // rax
  __int64 v35; // rdx
  void *v36; // rax
  __int64 v37; // rax
  unsigned __int64 v38; // rdi
  unsigned __int64 v39; // r8
  unsigned __int64 v40; // r9
  LPCWSTR v41; // r10
  LPCWSTR *v42; // rax
  int v43; // ecx
  int v44; // ebx
  int v45; // edx
  size_t v46; // rax
  WCHAR *v47; // r8
  LSTATUS v48; // ebx
  size_t v49; // rax
  __int64 v50; // rax
  __int64 v51; // rdx
  void *v52; // rax
  __int64 v53; // rax
  unsigned __int64 v54; // rdi
  unsigned __int64 v55; // r8
  unsigned __int64 v56; // r9
  LPCWSTR v57; // r10
  LPCWSTR *v58; // rax
  int v59; // ecx
  int v60; // ebx
  int v61; // edx
  size_t v62; // rax
  const WCHAR *v63; // r8
  LSTATUS v64; // ebx
  size_t v65; // rax
  __int64 v66; // rax
  __int64 v67; // rdx
  void *v68; // rax
  __int64 v69; // rax
  unsigned __int64 v70; // rdi
  unsigned __int64 v71; // r8
  unsigned __int64 v72; // r9
  LPCWSTR v73; // r10
  LPCWSTR *v74; // rax
  int v75; // ecx
  int v76; // ebx
  int v77; // edx
  size_t v78; // rax
  const WCHAR *v79; // r8
  LSTATUS v80; // ebx
  size_t v81; // rax
  __int64 v82; // rax
  __int64 v83; // rdx
  void *v84; // rax
  __int64 v85; // rax
  unsigned __int64 v86; // rdi
  unsigned __int64 v87; // r8
  unsigned __int64 v88; // r9
  LPCWSTR v89; // r10
  LPCWSTR *v90; // rax
  int v91; // ecx
  int v92; // ebx
  int v93; // edx
  size_t v94; // rax
  __int64 v95; // rdx
  size_t v96; // rax
  __int64 v97; // rax
  __int64 v98; // rdx
  void *v99; // rax
  __m128 *v100; // rax
  unsigned __int64 v101; // rbx
  unsigned __int64 v102; // rdi
  unsigned __int64 v103; // r8
  unsigned __int64 v104; // r9
  __m128 *v105; // rax
  __int32 v106; // ecx
  int v107; // edx
  int v108; // ecx
  unsigned int v109; // edx
  unsigned int v110; // ecx
  __int64 v111; // rax
  __int64 v112; // rbx
  const CHAR *v113; // r8
  __int64 v114; // rdi
  WCHAR *v115; // rcx
  const CHAR *v116; // r8
  __int64 v117; // rdx
  void *v118; // rax
  __int64 v119; // rax
  unsigned __int64 v120; // rbx
  unsigned __int64 v121; // rdi
  unsigned __int64 v122; // r8
  WCHAR *v123; // r9
  WCHAR *v124; // rax
  int v125; // ecx
  int v126; // edx
  int v127; // ecx
  unsigned int v128; // edx
  unsigned int v129; // ecx
  wchar_t String[8]; // [rsp+40h] [rbp-C0h] BYREF
  __m128 v132; // [rsp+50h] [rbp-B0h]
  __m128 v133; // [rsp+60h] [rbp-A0h]
  __m128 v134; // [rsp+70h] [rbp-90h]
  __m128 v135; // [rsp+80h] [rbp-80h]
  __m128 v136; // [rsp+90h] [rbp-70h]
  __m128 v137; // [rsp+A0h] [rbp-60h]
  __m128 v138; // [rsp+B0h] [rbp-50h] BYREF
  __m128 v139; // [rsp+C0h] [rbp-40h]
  __m128 v140; // [rsp+D0h] [rbp-30h]
  __m128 v141; // [rsp+E0h] [rbp-20h]
  __m128 v142; // [rsp+F0h] [rbp-10h]
  __m128 v143; // [rsp+100h] [rbp+0h]
  __m128 v144; // [rsp+110h] [rbp+10h]
  __int128 v145; // [rsp+120h] [rbp+20h] BYREF
  __int64 v146; // [rsp+130h] [rbp+30h]
  __int64 v147; // [rsp+138h] [rbp+38h]
  DWORD pcbData[4]; // [rsp+140h] [rbp+40h] BYREF
  LPCWSTR lpValue[2]; // [rsp+150h] [rbp+50h] BYREF
  __m128 v150; // [rsp+160h] [rbp+60h]
  __m128 v151; // [rsp+170h] [rbp+70h] BYREF
  __m128 v152; // [rsp+180h] [rbp+80h]
  HKEY v153[2]; // [rsp+190h] [rbp+90h] BYREF
  WCHAR RootPathName[8]; // [rsp+1A0h] [rbp+A0h] BYREF
  __int128 v155; // [rsp+1B0h] [rbp+B0h]
  DWORD nSize; // [rsp+1C0h] [rbp+C0h] BYREF
  DWORD VolumeSerialNumber; // [rsp+1C4h] [rbp+C4h] BYREF
  HKEY hKey; // [rsp+1C8h] [rbp+C8h] BYREF
  HKEY hkey; // [rsp+1D0h] [rbp+D0h] BYREF
  CHAR Buffer[16]; // [rsp+1D8h] [rbp+D8h] BYREF

  v0 = sub_1803DA590(0x10u);
  *(_QWORD *)pcbData = v0;
  *(_OWORD *)v0 = 0;
  *(_DWORD *)v0 = _mm_cvtsi128_si32((__m128i)_mm_andnot_ps(
                                               (__m128)_mm_cvtsi32_si128(0x3020100u),
                                               (__m128)xmmword_1804940A0));
  *(_DWORD *)(v0 + 4) = _mm_cvtsi128_si32((__m128i)_mm_andnot_ps(
                                                     (__m128)_mm_cvtsi32_si128(0x7060504u),
                                                     (__m128)xmmword_1804940A0));
  *(_DWORD *)(v0 + 8) = _mm_cvtsi128_si32((__m128i)_mm_andnot_ps(
                                                     (__m128)_mm_cvtsi32_si128(0xB0A0908u),
                                                     (__m128)xmmword_1804940A0));
  for ( i = 12; i < 15; ++i )
    *(_BYTE *)((unsigned int)i + v0) = ~(_BYTE)i;
  *(__m128i *)lpValue = 0;
  _RAX = 2147483649LL;
  __asm { cpuid }
  LODWORD(_RCX) = _RAX + _RBX + _RDX + (_RCX | 0x8000);
  LODWORD(_RBX) = *(_DWORD *)v0 ^ (_RCX + 787700797);
  *(_DWORD *)(v0 + 4) ^= _RCX + 1850790757;
  *(_DWORD *)(v0 + 8) ^= _RCX + 1941169401;
  LODWORD(_RDX) = *(_DWORD *)(v0 + 12) ^ (_RCX + 436487553);
  *(_DWORD *)v0 = _RDX ^ _RBX;
  *(_DWORD *)(v0 + 12) = _RDX ^ ((_RDX ^ _RBX) + 1023801297 * _RBX);
  LOBYTE(_RDX) = *(_BYTE *)(v0 + 15);
  LOBYTE(_RCX) = *(_BYTE *)(v0 + 14);
  *(_BYTE *)v0 = _RCX + _RDX;
  *(_BYTE *)(v0 + 14) = _RCX + 2 * _RDX;
  VolumeSerialNumber = 0;
  *(_QWORD *)RootPathName = 0xFEF6678317716910uLL;
  *(_QWORD *)&RootPathName[4] = 0x86AA31816ABAB328uLL;
  lpValue[0] = (LPCWSTR)0xFED967AC174B6953LL;
  *(_QWORD *)pcbData = 0x86AA31816ABAB328uLL;
  lpValue[1] = (LPCWSTR)0x86AA31816ABAB328LL;
  *(__m128 *)RootPathName = _mm_xor_ps(*(__m128 *)RootPathName, *(__m128 *)lpValue);
  GetVolumeInformationW(RootPathName, nullptr, 0, &VolumeSerialNumber, nullptr, nullptr, nullptr, 0);
  v7 = VolumeSerialNumber;
  LODWORD(_RBX) = *(_DWORD *)v0 ^ (VolumeSerialNumber + 787700797);
  *(_DWORD *)(v0 + 4) ^= VolumeSerialNumber + 1850790757;
  *(_DWORD *)(v0 + 8) ^= v7 + 1941169401;
  v8 = *(_DWORD *)(v0 + 12) ^ (v7 + 436487553);
  *(_DWORD *)v0 = v8 ^ _RBX;
  *(_DWORD *)(v0 + 12) = v8 ^ ((v8 ^ _RBX) + 1023801297 * _RBX);
  LOBYTE(_RBX) = *(_BYTE *)(v0 + 15);
  LOBYTE(v8) = *(_BYTE *)(v0 + 14);
  *(_BYTE *)v0 = v8 + _RBX;
  *(_BYTE *)(v0 + 14) = v8 + 2 * _RBX;
  nSize = 16;
  memset(Buffer, 0, sizeof(Buffer));
  GetComputerNameA(Buffer, &nSize);
  for ( j = 0; j < nSize; j += 4 )
  {
    v10 = *(_DWORD *)&Buffer[j];
    v11 = *(_DWORD *)v0 ^ (v10 + 787700797);
    *(_DWORD *)(v0 + 4) ^= v10 + 1850790757;
    *(_DWORD *)(v0 + 8) ^= v10 + 1941169401;
    v12 = *(_DWORD *)(v0 + 12) ^ (v10 + 436487553);
    *(_DWORD *)v0 = v11 ^ v12;
    *(_DWORD *)(v0 + 12) = v12 ^ ((v11 ^ v12) + 1023801297 * v11);
    LOBYTE(v12) = *(_BYTE *)(v0 + 15);
    LOBYTE(v10) = *(_BYTE *)(v0 + 14);
    *(_BYTE *)v0 = v10 + v12;
    *(_BYTE *)(v0 + 14) = v10 + 2 * v12;
  }
  hkey = nullptr;
  wmemcpy(
    String,
    L"椀ᜒ柿ﺍ덭櫷㇝蛩ⱨ덕꘠릲㶄홍瑬젏멙ಟﰲ⛳큠녣㎀䨼跍尰䆙ཙ塯潜ॽ廇ᤖ瓽㙎䣄䓦냴勮",
    40);
  v136.m128_u64[0] = 0xD9B1EC257F91B70BuLL;
  v136.m128_u64[1] = 0x4B11E3935AE60D5FLL;
  v137.m128_u64[0] = 0x5ACE51184FB1FC70LL;
  v137.m128_u64[1] = 0xAF3E1A9DD0D9B874uLL;
  v138.m128_u64[0] = 0xFED967AC174B6953uLL;
  v138.m128_u64[1] = 0x86AA31816ABAB328uLL;
  v139.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
  v139.m128_u64[1] = 0xC860742FD6393DEAuLL;
  v140.m128_u64[0] = 0x269CFC400CEBBA37LL;
  v140.m128_u64[1] = 0x4A4833E5B130D00CLL;
  v141.m128_u64[0] = 0xF3741F65C738D91LL;
  v141.m128_u64[1] = 0x9116F33581DE96ELL;
  v142.m128_u64[0] = 0x363D748419455E9BLL;
  v142.m128_u64[1] = 0x52A7B099448348B0LL;
  v143.m128_u64[0] = 0xD9C3EC4A7FF7B765uLL;
  v143.m128_u64[1] = 0x4B78E3E75A870D32LL;
  v144.m128_u64[0] = 0x5ACE51184FDFFC1FLL;
  *(_QWORD *)pcbData = 0xAF3E1A9DD0D9B874uLL;
  v144.m128_u64[1] = 0xAF3E1A9DD0D9B874uLL;
  *(__m128 *)String = _mm_xor_ps(*(__m128 *)String, v138);
  v132 = _mm_xor_ps(v132, v139);
  v133 = _mm_xor_ps(v133, v140);
  v134 = _mm_xor_ps(v134, v141);
  v135 = _mm_xor_ps(v135, v142);
  v136 = _mm_xor_ps(v136, v143);
  v137 = _mm_xor_ps(v137, v144);
  v151 = 0;
  v152 = 0u;
  v13 = wcslen(String);
  sub_18021FED0(&v151, String, v13);
  sub_1801FADD0(&hkey, v14, &v151);
  sub_1801F7350(&v151);
  *(_QWORD *)String = 0xFEA967C117246910uLL;
  *(_QWORD *)&String[4] = 0x86D831E46ACEB35DuLL;
  v132.m128_u64[0] = 0xB9B3A620B3462C55uLL;
  v132.m128_u64[1] = 0xC805745DD6583D9DuLL;
  v133.m128_u64[0] = 0x269CFC400C8FBA7ELL;
  v133.m128_u64[1] = 0x4A4833E5B130D00CLL;
  v138.m128_u64[0] = 0xFED967AC174B6953uLL;
  v138.m128_u64[1] = 0x86AA31816ABAB328uLL;
  v139.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
  v139.m128_u64[1] = 0xC860742FD6393DEAuLL;
  v140.m128_u64[0] = 0x269CFC400CEBBA37LL;
  *(_QWORD *)pcbData = 0x4A4833E5B130D00CLL;
  v140.m128_u64[1] = 0x4A4833E5B130D00CLL;
  *(__m128 *)String = _mm_xor_ps(*(__m128 *)String, v138);
  v132 = _mm_xor_ps(v132, v139);
  v133 = _mm_xor_ps(v133, v140);
  *(_OWORD *)lpValue = 0;
  v150 = 0u;
  v15 = wcslen(String);
  sub_18021FED0(lpValue, String, v15);
  pcbData[0] = 0;
  v16 = (const WCHAR *)lpValue;
  if ( v150.m128_u64[1] > 7 )
    v16 = lpValue[0];
  ValueW = RegGetValueW(hkey, nullptr, v16, 2u, nullptr, nullptr, pcbData);
  sub_1801F7350(lpValue);
  if ( ValueW == 0 )
  {
    *(_QWORD *)String = 0xFEA967C117246910uLL;
    *(_QWORD *)&String[4] = 0x86D831E46ACEB35DuLL;
    v132.m128_u64[0] = 0xB9B3A620B3462C55uLL;
    v132.m128_u64[1] = 0xC805745DD6583D9DuLL;
    v133.m128_u64[0] = 0x269CFC400C8FBA7ELL;
    v133.m128_u64[1] = 0x4A4833E5B130D00CLL;
    v138.m128_u64[0] = 0xFED967AC174B6953uLL;
    v138.m128_u64[1] = 0x86AA31816ABAB328uLL;
    v139.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
    v139.m128_u64[1] = 0xC860742FD6393DEAuLL;
    v140.m128_u64[0] = 0x269CFC400CEBBA37LL;
    *(_QWORD *)pcbData = 0x4A4833E5B130D00CLL;
    v140.m128_u64[1] = 0x4A4833E5B130D00CLL;
    *(__m128 *)String = _mm_xor_ps(*(__m128 *)String, v138);
    v132 = _mm_xor_ps(v132, v139);
    v133 = _mm_xor_ps(v133, v140);
    *(_OWORD *)lpValue = 0;
    v150 = 0u;
    v18 = wcslen(String);
    sub_18021FED0(lpValue, String, v18);
    v19 = sub_1801FB010(&hkey, &v145, lpValue);
    sub_1801FB750(RootPathName, v19);
    sub_1801F7350(&v145);
    sub_1801F7350(lpValue);
    v20 = 0;
    v21 = v155;
    if ( (_QWORD)v155 != 0 )
    {
      v22 = *((_QWORD *)&v155 + 1);
      v23 = *(WCHAR **)RootPathName;
      do
      {
        v24 = RootPathName;
        if ( v22 > 7 )
          v24 = v23;
        v25 = *(_DWORD *)&v24[v20];
        v26 = *(_DWORD *)v0 ^ (v25 + 787700797);
        *(_DWORD *)(v0 + 4) ^= v25 + 1850790757;
        *(_DWORD *)(v0 + 8) ^= v25 + 1941169401;
        v27 = *(_DWORD *)(v0 + 12) ^ (v25 + 436487553);
        *(_DWORD *)v0 = v26 ^ v27;
        *(_DWORD *)(v0 + 12) = v27 ^ ((v26 ^ v27) + 1023801297 * v26);
        LOBYTE(v27) = *(_BYTE *)(v0 + 15);
        LOBYTE(v25) = *(_BYTE *)(v0 + 14);
        *(_BYTE *)v0 = v25 + v27;
        *(_BYTE *)(v0 + 14) = v25 + 2 * v27;
        v20 += 4LL;
      }
      while ( v20 < v21 );
    }
    sub_1801F7350(RootPathName);
  }
  v153[0] = nullptr;
  wmemcpy(
    String,
    L"椛ᜊ柾ﺝ덿櫻㇓蛯ⱁ덣ꘗ름㶩홫瑦젰멣ಢﰏ⛒큐녣㎜䨻跥尖䆛ཫ塔潼ू庛᥅璄㘽䢰䒃낙劧",
    40);
  v138.m128_u64[0] = 0xFED967AC174B6953uLL;
  v138.m128_u64[1] = 0x86AA31816ABAB328uLL;
  v139.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
  v139.m128_u64[1] = 0xC860742FD6393DEAuLL;
  v140.m128_u64[0] = 0x269CFC400CEBBA37LL;
  v140.m128_u64[1] = 0x4A4833E5B130D00CLL;
  v141.m128_u64[0] = 0xF3741F65C738D91LL;
  v141.m128_u64[1] = 0x9116F33581DE96ELL;
  v142.m128_u64[0] = 0x363D748419455E9BLL;
  *(_QWORD *)pcbData = 0x52A7B099448348B0LL;
  v142.m128_u64[1] = 0x52A7B099448348B0LL;
  *(__m128 *)String = _mm_xor_ps(*(__m128 *)String, v138);
  v132 = _mm_xor_ps(v132, v139);
  v133 = _mm_xor_ps(v133, v140);
  v134 = _mm_xor_ps(v134, v141);
  v135 = _mm_xor_ps(v135, v142);
  v145 = 0;
  v146 = 0;
  v147 = 0;
  v28 = wcslen(String);
  sub_18021FED0(&v145, String, v28);
  sub_1801FADD0(v153, v29, &v145);
  sub_1801F7350(&v145);
  lpValue[0] = (LPCWSTR)0xFE8A67E317026911LL;
  lpValue[1] = (LPCWSTR)0x86CE31EF6ADFB37ELL;
  v150.m128_u64[0] = 0xB9D7A652B3552C72uLL;
  v150.m128_u64[1] = 0xC860742FD6393DEAuLL;
  v151.m128_u64[0] = 0xFED967AC174B6953uLL;
  v151.m128_u64[1] = 0x86AA31816ABAB328uLL;
  v152.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
  *(_QWORD *)pcbData = 0xC860742FD6393DEAuLL;
  v152.m128_u64[1] = 0xC860742FD6393DEAuLL;
  *(__m128 *)lpValue = _mm_xor_ps(*(__m128 *)lpValue, v151);
  v150 = _mm_xor_ps(v150, v152);
  *(_OWORD *)RootPathName = 0;
  v155 = 0u;
  v30 = wcslen((const wchar_t *)lpValue);
  sub_18021FED0(RootPathName, lpValue, v30);
  pcbData[0] = 0;
  v31 = RootPathName;
  if ( *((_QWORD *)&v155 + 1) > 7u )
    v31 = *(WCHAR **)RootPathName;
  v32 = RegGetValueW(v153[0], nullptr, v31, 2u, nullptr, nullptr, pcbData);
  sub_1801F7350(RootPathName);
  if ( v32 == 0 )
  {
    lpValue[0] = (LPCWSTR)0xFE8A67E317026911LL;
    lpValue[1] = (LPCWSTR)0x86CE31EF6ADFB37ELL;
    v150.m128_u64[0] = 0xB9D7A652B3552C72uLL;
    v150.m128_u64[1] = 0xC860742FD6393DEAuLL;
    v151.m128_u64[0] = 0xFED967AC174B6953uLL;
    v151.m128_u64[1] = 0x86AA31816ABAB328uLL;
    v152.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
    *(_QWORD *)pcbData = 0xC860742FD6393DEAuLL;
    v152.m128_u64[1] = 0xC860742FD6393DEAuLL;
    *(__m128 *)lpValue = _mm_xor_ps(*(__m128 *)lpValue, v151);
    v150 = _mm_xor_ps(v150, v152);
    v151 = 0;
    v152 = 0u;
    v33 = wcslen((const wchar_t *)lpValue);
    sub_18021FED0(&v151, lpValue, v33);
    v34 = sub_1801FB010(v153, &v138, &v151);
    v35 = -*(_DWORD *)(v34 + 16) & 3;
    if ( *(_QWORD *)(v34 + 16) >= (unsigned __int64)(v35 + *(_QWORD *)(v34 + 16)) )
    {
      sub_1801F7050(lpValue, v34);
    }
    else
    {
      v36 = (void *)sub_18021F5F0(RootPathName, v35, 32);
      v37 = sub_18021FFB0(v36);
      *(_OWORD *)lpValue = *(_OWORD *)v37;
      v150 = *(__m128 *)(v37 + 16);
      *(_QWORD *)(v37 + 16) = 0;
      *(_QWORD *)(v37 + 24) = 7;
      *(_WORD *)v37 = 0;
      sub_1801F7350(RootPathName);
    }
    sub_1801F7350(&v138);
    sub_1801F7350(&v151);
    v38 = 0;
    v39 = v150.m128_u64[0];
    if ( v150.m128_u64[0] != 0 )
    {
      v40 = v150.m128_u64[1];
      v41 = lpValue[0];
      do
      {
        v42 = lpValue;
        if ( v40 > 7 )
          v42 = (LPCWSTR *)v41;
        v43 = (int)v42[v38 / 4];
        v44 = *(_DWORD *)v0 ^ (v43 + 787700797);
        *(_DWORD *)(v0 + 4) ^= v43 + 1850790757;
        *(_DWORD *)(v0 + 8) ^= v43 + 1941169401;
        v45 = *(_DWORD *)(v0 + 12) ^ (v43 + 436487553);
        *(_DWORD *)v0 = v44 ^ v45;
        *(_DWORD *)(v0 + 12) = v45 ^ ((v44 ^ v45) + 1023801297 * v44);
        LOBYTE(v45) = *(_BYTE *)(v0 + 15);
        LOBYTE(v43) = *(_BYTE *)(v0 + 14);
        *(_BYTE *)v0 = v43 + v45;
        *(_BYTE *)(v0 + 14) = v43 + 2 * v45;
        v38 += 4LL;
      }
      while ( v38 < v39 );
    }
    sub_1801F7350(lpValue);
  }
  lpValue[0] = (LPCWSTR)0xFE8A67E317026911LL;
  lpValue[1] = (LPCWSTR)0x86CF31ED6ADFB37ALL;
  v150.m128_u64[0] = 0xB993A637B3542C7CuLL;
  v150.m128_u64[1] = 0xC860744AD64D3D8BuLL;
  v151.m128_u64[0] = 0xFED967AC174B6953uLL;
  v151.m128_u64[1] = 0x86AA31816ABAB328uLL;
  v152.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
  *(_QWORD *)pcbData = 0xC860742FD6393DEAuLL;
  v152.m128_u64[1] = 0xC860742FD6393DEAuLL;
  *(__m128 *)lpValue = _mm_xor_ps(*(__m128 *)lpValue, v151);
  v150 = _mm_xor_ps(v150, v152);
  *(_OWORD *)RootPathName = 0;
  v155 = 0u;
  v46 = wcslen((const wchar_t *)lpValue);
  sub_18021FED0(RootPathName, lpValue, v46);
  pcbData[0] = 0;
  v47 = RootPathName;
  if ( *((_QWORD *)&v155 + 1) > 7u )
    v47 = *(WCHAR **)RootPathName;
  v48 = RegGetValueW(v153[0], nullptr, v47, 2u, nullptr, nullptr, pcbData);
  sub_1801F7350(RootPathName);
  if ( v48 == 0 )
  {
    lpValue[0] = (LPCWSTR)0xFE8A67E317026911LL;
    lpValue[1] = (LPCWSTR)0x86CF31ED6ADFB37ALL;
    v150.m128_u64[0] = 0xB993A637B3542C7CuLL;
    v150.m128_u64[1] = 0xC860744AD64D3D8BuLL;
    v151.m128_u64[0] = 0xFED967AC174B6953uLL;
    v151.m128_u64[1] = 0x86AA31816ABAB328uLL;
    v152.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
    *(_QWORD *)pcbData = 0xC860742FD6393DEAuLL;
    v152.m128_u64[1] = 0xC860742FD6393DEAuLL;
    *(__m128 *)lpValue = _mm_xor_ps(*(__m128 *)lpValue, v151);
    v150 = _mm_xor_ps(v150, v152);
    v151 = 0;
    v152 = 0u;
    v49 = wcslen((const wchar_t *)lpValue);
    sub_18021FED0(&v151, lpValue, v49);
    v50 = sub_1801FB010(v153, RootPathName, &v151);
    v51 = -*(_DWORD *)(v50 + 16) & 3;
    if ( *(_QWORD *)(v50 + 16) >= (unsigned __int64)(v51 + *(_QWORD *)(v50 + 16)) )
    {
      sub_1801F7050(lpValue, v50);
    }
    else
    {
      v52 = (void *)sub_18021F5F0(&v138, v51, 32);
      v53 = sub_18021FFB0(v52);
      *(_OWORD *)lpValue = *(_OWORD *)v53;
      v150 = *(__m128 *)(v53 + 16);
      *(_QWORD *)(v53 + 16) = 0;
      *(_QWORD *)(v53 + 24) = 7;
      *(_WORD *)v53 = 0;
      sub_1801F7350(&v138);
    }
    sub_1801F7350(RootPathName);
    sub_1801F7350(&v151);
    v54 = 0;
    v55 = v150.m128_u64[0];
    if ( v150.m128_u64[0] != 0 )
    {
      v56 = v150.m128_u64[1];
      v57 = lpValue[0];
      do
      {
        v58 = lpValue;
        if ( v56 > 7 )
          v58 = (LPCWSTR *)v57;
        v59 = (int)v58[v54 / 4];
        v60 = *(_DWORD *)v0 ^ (v59 + 787700797);
        *(_DWORD *)(v0 + 4) ^= v59 + 1850790757;
        *(_DWORD *)(v0 + 8) ^= v59 + 1941169401;
        v61 = *(_DWORD *)(v0 + 12) ^ (v59 + 436487553);
        *(_DWORD *)v0 = v60 ^ v61;
        *(_DWORD *)(v0 + 12) = v61 ^ ((v60 ^ v61) + 1023801297 * v60);
        LOBYTE(v61) = *(_BYTE *)(v0 + 15);
        LOBYTE(v59) = *(_BYTE *)(v0 + 14);
        *(_BYTE *)v0 = v59 + v61;
        *(_BYTE *)(v0 + 14) = v59 + 2 * v61;
        v54 += 4LL;
      }
      while ( v54 < v55 );
    }
    sub_1801F7350(lpValue);
  }
  *(_QWORD *)String = 0xFEAD67DF17326900uLL;
  *(_QWORD *)&String[4] = 0x86CB31CC6AD7B34DuLL;
  v132.m128_u64[0] = 0xB9B6A634B3522C73uLL;
  v132.m128_u64[1] = 0xC812745AD64D3D89uLL;
  v133.m128_u64[0] = 0x269CFC400C99BA52LL;
  v133.m128_u64[1] = 0x4A4833E5B130D00CLL;
  v138.m128_u64[0] = 0xFED967AC174B6953uLL;
  v138.m128_u64[1] = 0x86AA31816ABAB328uLL;
  v139.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
  v139.m128_u64[1] = 0xC860742FD6393DEAuLL;
  v140.m128_u64[0] = 0x269CFC400CEBBA37LL;
  *(_QWORD *)pcbData = 0x4A4833E5B130D00CLL;
  v140.m128_u64[1] = 0x4A4833E5B130D00CLL;
  *(__m128 *)String = _mm_xor_ps(*(__m128 *)String, v138);
  v132 = _mm_xor_ps(v132, v139);
  v133 = _mm_xor_ps(v133, v140);
  *(_OWORD *)lpValue = 0;
  v150 = 0u;
  v62 = wcslen(String);
  sub_18021FED0(lpValue, String, v62);
  pcbData[0] = 0;
  v63 = (const WCHAR *)lpValue;
  if ( v150.m128_u64[1] > 7 )
    v63 = lpValue[0];
  v64 = RegGetValueW(v153[0], nullptr, v63, 2u, nullptr, nullptr, pcbData);
  sub_1801F7350(lpValue);
  if ( v64 == 0 )
  {
    *(_QWORD *)String = 0xFEAD67DF17326900uLL;
    *(_QWORD *)&String[4] = 0x86CB31CC6AD7B34DuLL;
    v132.m128_u64[0] = 0xB9B6A634B3522C73uLL;
    v132.m128_u64[1] = 0xC812745AD64D3D89uLL;
    v133.m128_u64[0] = 0x269CFC400C99BA52LL;
    v133.m128_u64[1] = 0x4A4833E5B130D00CLL;
    v138.m128_u64[0] = 0xFED967AC174B6953uLL;
    v138.m128_u64[1] = 0x86AA31816ABAB328uLL;
    v139.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
    v139.m128_u64[1] = 0xC860742FD6393DEAuLL;
    v140.m128_u64[0] = 0x269CFC400CEBBA37LL;
    *(_QWORD *)pcbData = 0x4A4833E5B130D00CLL;
    v140.m128_u64[1] = 0x4A4833E5B130D00CLL;
    *(__m128 *)String = _mm_xor_ps(*(__m128 *)String, v138);
    v132 = _mm_xor_ps(v132, v139);
    v133 = _mm_xor_ps(v133, v140);
    v151 = 0;
    v152 = 0u;
    v65 = wcslen(String);
    sub_18021FED0(&v151, String, v65);
    v66 = sub_1801FB010(v153, RootPathName, &v151);
    v67 = -*(_DWORD *)(v66 + 16) & 3;
    if ( *(_QWORD *)(v66 + 16) >= (unsigned __int64)(v67 + *(_QWORD *)(v66 + 16)) )
    {
      sub_1801F7050(lpValue, v66);
    }
    else
    {
      v68 = (void *)sub_18021F5F0(&v138, v67, 32);
      v69 = sub_18021FFB0(v68);
      *(_OWORD *)lpValue = *(_OWORD *)v69;
      v150 = *(__m128 *)(v69 + 16);
      *(_QWORD *)(v69 + 16) = 0;
      *(_QWORD *)(v69 + 24) = 7;
      *(_WORD *)v69 = 0;
      sub_1801F7350(&v138);
    }
    sub_1801F7350(RootPathName);
    sub_1801F7350(&v151);
    v70 = 0;
    v71 = v150.m128_u64[0];
    if ( v150.m128_u64[0] != 0 )
    {
      v72 = v150.m128_u64[1];
      v73 = lpValue[0];
      do
      {
        v74 = lpValue;
        if ( v72 > 7 )
          v74 = (LPCWSTR *)v73;
        v75 = (int)v74[v70 / 4];
        v76 = *(_DWORD *)v0 ^ (v75 + 787700797);
        *(_DWORD *)(v0 + 4) ^= v75 + 1850790757;
        *(_DWORD *)(v0 + 8) ^= v75 + 1941169401;
        v77 = *(_DWORD *)(v0 + 12) ^ (v75 + 436487553);
        *(_DWORD *)v0 = v76 ^ v77;
        *(_DWORD *)(v0 + 12) = v77 ^ ((v76 ^ v77) + 1023801297 * v76);
        LOBYTE(v77) = *(_BYTE *)(v0 + 15);
        LOBYTE(v75) = *(_BYTE *)(v0 + 14);
        *(_BYTE *)v0 = v75 + v77;
        *(_BYTE *)(v0 + 14) = v75 + 2 * v77;
        v70 += 4LL;
      }
      while ( v70 < v71 );
    }
    sub_1801F7350(lpValue);
  }
  wmemcpy(String, L"椀ᜲ柟ﺭ덍櫗㇑蛘Ⱳ덃꘧릴㶞홷瑎젍멒೫ﱀ⚜퀌넰㏥䩈", 24);
  v138.m128_u64[0] = 0xFED967AC174B6953uLL;
  v138.m128_u64[1] = 0x86AA31816ABAB328uLL;
  v139.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
  v139.m128_u64[1] = 0xC860742FD6393DEAuLL;
  v140.m128_u64[0] = 0x269CFC400CEBBA37LL;
  *(_QWORD *)pcbData = 0x4A4833E5B130D00CLL;
  v140.m128_u64[1] = 0x4A4833E5B130D00CLL;
  *(__m128 *)String = _mm_xor_ps(*(__m128 *)String, v138);
  v132 = _mm_xor_ps(v132, v139);
  v133 = _mm_xor_ps(v133, v140);
  *(_OWORD *)lpValue = 0;
  v150 = 0u;
  v78 = wcslen(String);
  sub_18021FED0(lpValue, String, v78);
  pcbData[0] = 0;
  v79 = (const WCHAR *)lpValue;
  if ( v150.m128_u64[1] > 7 )
    v79 = lpValue[0];
  v80 = RegGetValueW(v153[0], nullptr, v79, 2u, nullptr, nullptr, pcbData);
  sub_1801F7350(lpValue);
  if ( v80 == 0 )
  {
    wmemcpy(String, L"椀ᜲ柟ﺭ덍櫗㇑蛘Ⱳ덃꘧릴㶞홷瑎젍멒೫ﱀ⚜퀌넰㏥䩈", 24);
    v138.m128_u64[0] = 0xFED967AC174B6953uLL;
    v138.m128_u64[1] = 0x86AA31816ABAB328uLL;
    v139.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
    v139.m128_u64[1] = 0xC860742FD6393DEAuLL;
    v140.m128_u64[0] = 0x269CFC400CEBBA37LL;
    *(_QWORD *)pcbData = 0x4A4833E5B130D00CLL;
    v140.m128_u64[1] = 0x4A4833E5B130D00CLL;
    *(__m128 *)String = _mm_xor_ps(v138, *(__m128 *)String);
    v132 = _mm_xor_ps(v132, v139);
    v133 = _mm_xor_ps(v133, v140);
    v151 = 0;
    v152 = 0u;
    v81 = wcslen(String);
    sub_18021FED0(&v151, String, v81);
    v82 = sub_1801FB010(v153, RootPathName, &v151);
    v83 = -*(_DWORD *)(v82 + 16) & 3;
    if ( *(_QWORD *)(v82 + 16) >= (unsigned __int64)(v83 + *(_QWORD *)(v82 + 16)) )
    {
      sub_1801F7050(lpValue, v82);
    }
    else
    {
      v84 = (void *)sub_18021F5F0(&v138, v83, 32);
      v85 = sub_18021FFB0(v84);
      *(_OWORD *)lpValue = *(_OWORD *)v85;
      v150 = *(__m128 *)(v85 + 16);
      *(_QWORD *)(v85 + 16) = 0;
      *(_QWORD *)(v85 + 24) = 7;
      *(_WORD *)v85 = 0;
      sub_1801F7350(&v138);
    }
    sub_1801F7350(RootPathName);
    sub_1801F7350(&v151);
    v86 = 0;
    v87 = v150.m128_u64[0];
    if ( v150.m128_u64[0] != 0 )
    {
      v88 = v150.m128_u64[1];
      v89 = lpValue[0];
      do
      {
        v90 = lpValue;
        if ( v88 > 7 )
          v90 = (LPCWSTR *)v89;
        v91 = (int)v90[v86 / 4];
        v92 = *(_DWORD *)v0 ^ (v91 + 787700797);
        *(_DWORD *)(v0 + 4) ^= v91 + 1850790757;
        *(_DWORD *)(v0 + 8) ^= v91 + 1941169401;
        v93 = *(_DWORD *)(v0 + 12) ^ (v91 + 436487553);
        *(_DWORD *)v0 = v92 ^ v93;
        *(_DWORD *)(v0 + 12) = v93 ^ ((v92 ^ v93) + 1023801297 * v92);
        LOBYTE(v93) = *(_BYTE *)(v0 + 15);
        LOBYTE(v91) = *(_BYTE *)(v0 + 14);
        *(_BYTE *)v0 = v91 + v93;
        *(_BYTE *)(v0 + 14) = v91 + 2 * v93;
        v86 += 4LL;
      }
      while ( v86 < v87 );
    }
    sub_1801F7350(lpValue);
  }
  hKey = nullptr;
  wmemcpy(
    String,
    L"椛ᜊ柾ﺝ덿櫻㇓蛯ⱁ덣ꘗ름㶩홫瑦젰멣ಢﰏ⛒큐녣㎜䨻跥尖䆛ཫ塸潝॥廩ᤤ瓨㙭䣂䓬냺勂",
    40);
  v136.m128_u64[0] = 0xD9B1EC257F84B716uLL;
  v136.m128_u64[1] = 0x4B78E3E75AB70D6ELL;
  v138.m128_u64[0] = 0xFED967AC174B6953uLL;
  v138.m128_u64[1] = 0x86AA31816ABAB328uLL;
  v139.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
  v139.m128_u64[1] = 0xC860742FD6393DEAuLL;
  v140.m128_u64[0] = 0x269CFC400CEBBA37LL;
  v140.m128_u64[1] = 0x4A4833E5B130D00CLL;
  v141.m128_u64[0] = 0xF3741F65C738D91LL;
  v141.m128_u64[1] = 0x9116F33581DE96ELL;
  v142.m128_u64[0] = 0x363D748419455E9BLL;
  v142.m128_u64[1] = 0x52A7B099448348B0LL;
  v143.m128_u64[0] = 0xD9C3EC4A7FF7B765uLL;
  *(_QWORD *)pcbData = 0x4B78E3E75A870D32LL;
  v143.m128_u64[1] = 0x4B78E3E75A870D32LL;
  *(__m128 *)String = _mm_xor_ps(*(__m128 *)String, v138);
  v132 = _mm_xor_ps(v132, v139);
  v133 = _mm_xor_ps(v133, v140);
  v134 = _mm_xor_ps(v134, v141);
  v135 = _mm_xor_ps(v135, v142);
  v136 = _mm_xor_ps(v136, v143);
  v151 = 0;
  v152 = 0u;
  v94 = wcslen(String);
  sub_18021FED0(&v151, String, v94);
  sub_1801FADD0(&hKey, v95, &v151);
  sub_1801F7350(&v151);
  *(_QWORD *)String = 0xFEBA67C317396903uLL;
  *(_QWORD *)&String[4] = 0x86C531F26AC9B34DuLL;
  v132.m128_u64[0] = 0xB9BAA633B3692C6FuLL;
  v132.m128_u64[1] = 0xC812745BD66A3D8FuLL;
  v133.m128_u64[0] = 0x269CFC270C85BA5ELL;
  v133.m128_u64[1] = 0x4A4833E5B130D00CLL;
  v138.m128_u64[0] = 0xFED967AC174B6953uLL;
  v138.m128_u64[1] = 0x86AA31816ABAB328uLL;
  v139.m128_u64[0] = 0xB9D7A652B3272C1DuLL;
  v139.m128_u64[1] = 0xC860742FD6393DEAuLL;
  v140.m128_u64[0] = 0x269CFC400CEBBA37LL;
  *(_QWORD *)pcbData = 0x4A4833E5B130D00CLL;
  v140.m128_u64[1] = 0x4A4833E5B130D00CLL;
  *(__m128 *)String = _mm_xor_ps(v138, *(__m128 *)String);
  v132 = _mm_xor_ps(v132, v139);
  v133 = _mm_xor_ps(v133, v140);
  v145 = 0;
  v146 = 0;
  v147 = 0;
  v96 = wcslen(String);
  sub_18021FED0(&v145, String, v96);
  v97 = sub_1801FB010(&hKey, RootPathName, &v145);
  v98 = -*(_DWORD *)(v97 + 16) & 3;
  if ( *(_QWORD *)(v97 + 16) >= (unsigned __int64)(v98 + *(_QWORD *)(v97 + 16)) )
  {
    sub_1801F7050(&v151, v97);
  }
  else
  {
    v99 = (void *)sub_18021F5F0(&v138, v98, 32);
    v100 = (__m128 *)sub_18021FFB0(v99);
    v151 = *v100;
    v152 = v100[1];
    v100[1].m128_u64[0] = 0;
    v100[1].m128_u64[1] = 7;
    v100->m128_i16[0] = 0;
    sub_1801F7350(&v138);
  }
  sub_1801F7350(RootPathName);
  sub_1801F7350(&v145);
  v101 = 0;
  v102 = v152.m128_u64[0];
  if ( v152.m128_u64[0] != 0 )
  {
    v103 = v152.m128_u64[1];
    v104 = v151.m128_u64[0];
    do
    {
      v105 = &v151;
      if ( v103 > 7 )
        v105 = (__m128 *)v104;
      v106 = v105->m128_i32[v101 / 2];
      v107 = *(_DWORD *)v0 ^ (v106 + 787700797);
      *(_DWORD *)(v0 + 4) ^= v106 + 1850790757;
      *(_DWORD *)(v0 + 8) ^= v106 + 1941169401;
      v108 = *(_DWORD *)(v0 + 12) ^ (v106 + 436487553);
      *(_DWORD *)v0 = v107 ^ v108;
      v109 = v108 ^ ((v107 ^ v108) + 1023801297 * v107);
      *(_DWORD *)(v0 + 12) = v109;
      v110 = HIBYTE(v109);
      v109 >>= 16;
      *(_BYTE *)v0 = v109 + v110;
      *(_BYTE *)(v0 + 14) = v109 + 2 * v110;
      v101 += 4LL;
    }
    while ( v101 < v102 );
  }
  v111 = sub_1801FB810(String, 0);
  v112 = v111;
  v113 = (const CHAR *)v111;
  if ( *(_QWORD *)(v111 + 24) > 0xFu )
    v113 = *(const CHAR **)v111;
  v114 = MultiByteToWideChar(0xFDE9u, 0, v113, *(_DWORD *)(v111 + 16), nullptr, 0);
  sub_18021F5F0(lpValue, v114, 0);
  v115 = (WCHAR *)lpValue;
  if ( v150.m128_u64[1] > 7 )
    v115 = (WCHAR *)lpValue[0];
  if ( *(_QWORD *)(v112 + 24) <= 0xFu )
    v116 = (const CHAR *)v112;
  else
    v116 = *(const CHAR **)v112;
  MultiByteToWideChar(0xFDE9u, 0, v116, *(_DWORD *)(v112 + 16), v115, v114);
  v117 = -v150.m128_i32[0] & 3;
  if ( v150.m128_u64[0] >= v117 + v150.m128_u64[0] )
  {
    sub_1801F7050(RootPathName, lpValue);
  }
  else
  {
    v118 = (void *)sub_18021F5F0(&v138, v117, 32);
    v119 = sub_18021FFB0(v118);
    *(_OWORD *)RootPathName = *(_OWORD *)v119;
    v155 = *(_OWORD *)(v119 + 16);
    *(_QWORD *)(v119 + 16) = 0;
    *(_QWORD *)(v119 + 24) = 7;
    *(_WORD *)v119 = 0;
    sub_1801F7350(&v138);
  }
  sub_1801F7350(lpValue);
  sub_1800960E0(String);
  v120 = 0;
  v121 = v155;
  if ( (_QWORD)v155 != 0 )
  {
    v122 = *((_QWORD *)&v155 + 1);
    v123 = *(WCHAR **)RootPathName;
    do
    {
      v124 = RootPathName;
      if ( v122 > 7 )
        v124 = v123;
      v125 = *(_DWORD *)&v124[v120];
      v126 = *(_DWORD *)v0 ^ (v125 + 787700797);
      *(_DWORD *)(v0 + 4) ^= v125 + 1850790757;
      *(_DWORD *)(v0 + 8) ^= v125 + 1941169401;
      v127 = *(_DWORD *)(v0 + 12) ^ (v125 + 436487553);
      *(_DWORD *)v0 = v126 ^ v127;
      v128 = v127 ^ ((v126 ^ v127) + 1023801297 * v126);
      *(_DWORD *)(v0 + 12) = v128;
      v129 = HIBYTE(v128);
      v128 >>= 16;
      *(_BYTE *)v0 = v128 + v129;
      *(_BYTE *)(v0 + 14) = v128 + 2 * v129;
      v120 += 4LL;
    }
    while ( v120 < v121 );
  }
  sub_1801F7350(RootPathName);
  sub_1801F7350(&v151);
  if ( hKey != nullptr )
  {
    if ( (unsigned __int64)(hKey + 0x20000000) > 5
      && hKey != HKEY_CURRENT_USER_LOCAL_SETTINGS
      && hKey != HKEY_PERFORMANCE_NLSTEXT
      && hKey != HKEY_PERFORMANCE_TEXT )
    {
      RegCloseKey(hKey);
    }
    hKey = nullptr;
  }
  if ( v153[0] != nullptr )
  {
    if ( (unsigned __int64)(v153[0] + 0x20000000) > 5
      && v153[0] != HKEY_CURRENT_USER_LOCAL_SETTINGS
      && v153[0] != HKEY_PERFORMANCE_NLSTEXT
      && v153[0] != HKEY_PERFORMANCE_TEXT )
    {
      RegCloseKey(v153[0]);
    }
    v153[0] = nullptr;
  }
  if ( hkey != nullptr
    && (unsigned __int64)(hkey + 0x20000000) > 5
    && hkey != HKEY_CURRENT_USER_LOCAL_SETTINGS
    && hkey != HKEY_PERFORMANCE_NLSTEXT
    && hkey != HKEY_PERFORMANCE_TEXT )
  {
    RegCloseKey(hkey);
  }
  return v0;
}
