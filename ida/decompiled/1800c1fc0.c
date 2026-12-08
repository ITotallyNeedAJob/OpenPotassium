// Hidden C++ exception states: #wind=1
bool __fastcall sub_1800C1FC0(__int64 a1, const CHAR *a2)
{
  CHAR Operation[16]; // [rsp+40h] [rbp-28h] BYREF
  __m128 v4; // [rsp+50h] [rbp-18h]

  *(_QWORD *)Operation = 0x14BF08BD2629216ALL;
  *(_QWORD *)&Operation[8] = 0x339CD8F482E1382ALL;
  v4.m128_u64[0] = 0x14BF08BD484C5105LL;
  v4.m128_u64[1] = 0x339CD8F482E1382ALL;
  *(__m128 *)Operation = _mm_xor_ps(*(__m128 *)Operation, v4);
  return (__int64)ShellExecuteA(nullptr, Operation, a2, nullptr, nullptr, 10) > 32;
}
