// Copyright 2026 ETH Zurich and University of Bologna.
// Solderpad Hardware License, Version 0.51, see LICENSE for details.
// SPDX-License-Identifier: SHL-0.51
//
// Author: Luca Caballero Cusin <lcaballero@ethz.ch>

#include "vector_macros.h"
#include "long_array.h"


// EW8 to EW64 to EW8
void TEST_RESHUFFLE_1(void) {
 
  // Load with eew = 8
  VSET(16, e8, m1);
  VLOAD_8(v1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
  VLOAD_8(v2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
  asm volatile("vadd.vv v3, v1, v2"); 

  // Reshuffle to eew = 64
  VSET(2, e64, m1);
  asm volatile("vadd.vv v4, v1, v2");
  
  VCMP_U64(1, v1, 0x0807060504030201, 0x100F0E0D0C0B0A09);
  VCMP_U64(2, v2, 0x0101010101010101, 0x0101010101010101);
  VCMP_U64(3, v4, 0x0908070605040302, 0x11100F0E0D0C0B0A);

  // Reshuffle back to eew = 8
  VSET(16, e8, m1);
  asm volatile("vadd.vv v5, v1, v2"); 

  // check we got back to base layout
  VCMP_U8(4, v1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
  VCMP_U8(5, v2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
  VCMP_U8(6, v5, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17);

}

// EW8 to EW16 to EW8
void TEST_RESHUFFLE_2(void) {
 
  VSET(16, e8, m1);
  VLOAD_8(v1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
  VLOAD_8(v2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
  asm volatile("vadd.vv v3, v1, v2"); 

  VSET(8, e16, m1);
  asm volatile("vadd.vv v3, v1, v2");
  VCMP_U16(7, v1, 0x0201,0x0403 , 0x0605 ,0x0807 , 0x0A09 , 0x0C0B, 0x0E0D, 0x100F);
  VCMP_U16(8, v2, 0x0101,0x0101 , 0x0101 ,0x0101 , 0x0101 , 0x0101, 0x0101, 0x0101);
  VCMP_U16(9, v3, 0x0302,0x0504 , 0x0706 ,0x0908 , 0x0B0A , 0x0D0C, 0x0F0E, 0x1110);

  VSET(16, e8, m1);
  asm volatile("vadd.vv v3, v1, v2");
  VCMP_U8(10 ,v1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
  VCMP_U8(11 ,v2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
  VCMP_U8(12 ,v3, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17);

}


// EW16 to EW64 to EW16
void TEST_RESHUFFLE_3(void) {
 
  VSET(8, e16, m1);
  VLOAD_16(v1, 0x0201,0x0403 , 0x0605 ,0x0807 , 0x0A09 , 0x0C0B, 0x0E0D, 0x100F);
  VLOAD_16(v2, 0x0101,0x0101 , 0x0101 ,0x0101 , 0x0101 , 0x0101, 0x0101, 0x0101);
  asm volatile("vadd.vv v3, v1, v2"); 

  VSET(2, e64, m1);
  asm volatile("vadd.vv v3, v1, v2");
  VCMP_U64(13, v1, 0x0807060504030201, 0x100F0E0D0C0B0A09);
  VCMP_U64(14, v2, 0x0101010101010101, 0x0101010101010101);
  VCMP_U64(15, v3, 0x0908070605040302, 0x11100F0E0D0C0B0A);

  VSET(8, e16, m1);
  asm volatile("vadd.vv v3, v1, v2"); 
  VCMP_U16(16, v1, 0x0201,0x0403 , 0x0605 ,0x0807 , 0x0A09 , 0x0C0B, 0x0E0D, 0x100F);
  VCMP_U16(17, v2, 0x0101,0x0101 , 0x0101 ,0x0101 , 0x0101 , 0x0101, 0x0101, 0x0101);
  VCMP_U16(18, v3, 0x0302,0x0504 , 0x0706 ,0x0908 , 0x0B0A , 0x0D0C, 0x0F0E, 0x1110);
}

// EW16 to EW32 to EW16
void TEST_RESHUFFLE_4(void) {
 
  VSET(8, e16, m1);
  VLOAD_16(v1, 0x0201,0x0403 , 0x0605 ,0x0807 , 0x0A09 , 0x0C0B, 0x0E0D, 0x100F);
  VLOAD_16(v2, 0x0101,0x0101 , 0x0101 ,0x0101 , 0x0101 , 0x0101, 0x0101, 0x0101);
  asm volatile("vadd.vv v3, v1, v2"); 

  VSET(4, e32, m1);
  asm volatile("vadd.vv v3, v1, v2");
  VCMP_U32(19, v1, 0x04030201, 0x08070605, 0x0C0B0A09, 0x100F0E0D);
  VCMP_U32(20, v2, 0x01010101, 0x01010101, 0x01010101, 0x01010101);
  VCMP_U32(21, v3, 0x05040302, 0x09080706, 0x0D0C0B0A, 0x11100F0E);

  VSET(8, e16, m1);
  asm volatile("vadd.vv v3, v1, v2"); 
  VCMP_U16(22, v1, 0x0201,0x0403 , 0x0605 ,0x0807 , 0x0A09 , 0x0C0B, 0x0E0D, 0x100F);
  VCMP_U16(23, v2, 0x0101,0x0101 , 0x0101 ,0x0101 , 0x0101 , 0x0101, 0x0101, 0x0101);
  VCMP_U16(24, v3, 0x0302,0x0504 , 0x0706 ,0x0908 , 0x0B0A , 0x0D0C, 0x0F0E, 0x1110);
}

// Length isn't multiple of 2
void TEST_RESHUFFLE_5(void) {
 
  VSET(30, e8, m1);
  VLOAD_8(v1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
  VLOAD_8(v2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
  asm volatile("vadd.vv v3, v1, v2"); 

  VSET(2, e64, m1);
  asm volatile("vadd.vv v4, v1, v2");
  VCMP_U64(25, v1, 0x0807060504030201, 0x010F0E0D0C0B0A09);
  VCMP_U64(26, v2, 0x0101010101010101, 0x0101010101010101);
  VCMP_U64(27, v4, 0x0908070605040302, 0x02100F0E0D0C0B0A);

  VSET(30, e8, m1);
  asm volatile("vadd.vv v4, v1, v2"); 
  VCMP_U8(28, v1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
  VCMP_U8(29, v2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
  VCMP_U8(30, v4, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);

}

void TEST_RESHUFFLE_6(void) {

  VSET(4096, e8, m2);
  
  static uint8_t LONG_I8_2[4096] __attribute__((aligned(128)));
  static uint8_t LONG_I8_3[4096] __attribute__((aligned(128)));
  static uint8_t LONG_I8_4[4096] __attribute__((aligned(128)));

  static uint16_t LONG_I16_5[2048] __attribute__((aligned(128)));
  static uint16_t LONG_I16_6[2048] __attribute__((aligned(128)));
  static uint16_t LONG_I16_7[2048] __attribute__((aligned(128)));

  int j=0;

  for (int i=0; i<4096; i++){
    if (j==64){
      j=0;
    }
    //LONG_I8[i]= j + 1;
    LONG_I8_2[i]= (uint8_t)0x02;
    LONG_I8_3[i]= (uint8_t)0x03;
    LONG_I8_4[i]= (uint8_t)0x05;

    if (i<2048){
      LONG_I16_5[i]= 0x0202;
      LONG_I16_6[i]= 0x0303;
      LONG_I16_7[i]= 0x0505;
    }
    j ++;
  }
  __asm__ volatile("fence");
  
  asm volatile("vle8.v v0, (%0)" ::"r"(&LONG_I8_2[0]));
  asm volatile("vle8.v v2, (%0)" ::"r"(&LONG_I8_3[0]));

  asm volatile("vadd.vv v4, v0, v2");
  LVCMP_U8(1, v4, LONG_I8_4);
  

  VSET(2048, e16, m2);
  asm volatile("vadd.vv v6, v0, v2");
  LVCMP_U16(31, v0, LONG_I16_5);
  LVCMP_U16(32, v2, LONG_I16_6);
  LVCMP_U16(33, v6, LONG_I16_7);

  VSET(4096, e8, m2);
  asm volatile("vadd.vv v4, v0, v2");
  LVCMP_U8(34, v0, LONG_I8_2);
  LVCMP_U8(35, v2, LONG_I8_3);
  LVCMP_U8(36, v4, LONG_I8_4);

}

// Long, index encoded vectors
void TEST_RESHUFFLE_7(void) {

  static uint16_t IDX_A[2048]  __attribute__((aligned(128)));
  static uint16_t IDX_B[2048]  __attribute__((aligned(128)));
  static uint16_t IDX_SUM[2048] __attribute__((aligned(128)));
  static uint16_t IDX_SUM_2[2048] __attribute__((aligned(128)));
  static uint16_t IDX_SUM_3[2048] __attribute__((aligned(128)));

  static uint8_t IDX_A8[4096]  __attribute__((aligned(128)));
  static uint8_t IDX_SUM8[4096] __attribute__((aligned(128)));
  static uint8_t IDX_SUM8_2[4096] __attribute__((aligned(128)));

  for (int i = 0; i < 2048; i++) {
    IDX_A[i]   = (uint16_t)i;
    IDX_B[i]   = (uint16_t)(3*i +1);
    IDX_SUM[i] = (uint16_t)(IDX_A[i] + IDX_B[i]);
    
  }
  for (int i = 0; i < 2048; i++) {
    IDX_A8[2 * i]     = (uint8_t)(IDX_A[i] & 0xFF);
    IDX_A8[2 * i + 1] = (uint8_t)(IDX_A[i] >> 8);
  }
  for (int i = 0; i < 2048; i++) {
    IDX_SUM8[2 * i]     = (uint8_t)(IDX_SUM[i] & 0xFF);
    IDX_SUM8[2 * i + 1] = (uint8_t)(IDX_SUM[i] >> 8);
  }
    for (int k = 0; k < 4096; k++) {
    IDX_SUM8_2[k] = (uint8_t)(IDX_SUM8[k] + IDX_A8[k]);
  }

  for (int i = 0; i < 2048; i++) {
    uint8_t lo = (uint8_t)(IDX_SUM8[2*i]   + IDX_A8[2*i]);
    uint8_t hi = (uint8_t)(IDX_SUM8[2*i+1] + IDX_A8[2*i+1]);
    IDX_SUM_2[i] = (uint16_t)lo | ((uint16_t)hi << 8);
    IDX_SUM_3[i] = (uint16_t)(IDX_A[i] + IDX_SUM_2[i]);
  }
  __asm__ volatile("fence");

  VSET(2048, e16, m2);
  asm volatile("vle16.v v0, (%0)" ::"r"(&IDX_A[0]));
  asm volatile("vle16.v v2, (%0)" ::"r"(&IDX_B[0]));
  asm volatile("vadd.vv v4, v0, v2");

  VSET(4096, e8, m2);
  asm volatile("vadd.vv v2, v0, v4");
  LVCMP_U8(37, v0, IDX_A8);
  LVCMP_U8(38, v4, IDX_SUM8);
  LVCMP_U8(39, v2, IDX_SUM8_2);
  
  VSET(2048, e16, m2);
  asm volatile("vadd.vv v4, v0, v2");
  LVCMP_U16(40, v0, IDX_A);
  LVCMP_U16(41, v2, IDX_SUM_2);
  LVCMP_U16(42, v4, IDX_SUM_3);

}

// EW32 to EW64 to EW32, LMUL = 8, all eight registers of each group are full
void TEST_RESHUFFLE_8(void) {

  // Same data seen as 32-bit and as 64-bit elements
  static union { uint32_t w[4096]; uint64_t d[2048]; } M8_A __attribute__((aligned(128)));
  static union { uint32_t w[4096]; uint64_t d[2048]; } M8_B __attribute__((aligned(128)));
  static uint32_t M8_SUM32[4096] __attribute__((aligned(128)));
  static uint64_t M8_SUM64[2048] __attribute__((aligned(128)));

  // The MSBs are set so that the 64-bit sum has a carry between its two halves
  for (int i = 0; i < 4096; i++) {
    M8_A.w[i]   = 0x80000000u + (uint32_t)i;
    M8_B.w[i]   = 0x80000000u + (uint32_t)(3*i + 1);
    M8_SUM32[i] = M8_A.w[i] + M8_B.w[i];
  }
  for (int i = 0; i < 2048; i++) {
    M8_SUM64[i] = M8_A.d[i] + M8_B.d[i];
  }
  __asm__ volatile("fence");

  VSET(4096, e32, m8);
  asm volatile("vle32.v v8, (%0)" ::"r"(&M8_A.w[0]));
  asm volatile("vle32.v v16, (%0)" ::"r"(&M8_B.w[0]));
  asm volatile("vadd.vv v24, v8, v16");
   // VSET(1, e32, m1);   // a smaller LMUL makes the dispatcher wait until Ara is idle

  // Reshuffle to eew = 64
  VSET(2048, e64, m8);
  asm volatile("vadd.vv v24, v8, v16");
  LVCMP_U64(43, v8,  M8_A.d);
  LVCMP_U64(44, v16, M8_B.d);
  LVCMP_U64(45, v24, M8_SUM64);

  // Reshuffle back to eew = 32
  VSET(4096, e32, m8);
  asm volatile("vadd.vv v24, v8, v16");
  LVCMP_U32(46, v8,  M8_A.w);
  LVCMP_U32(47, v16, M8_B.w);
  LVCMP_U32(48, v24, M8_SUM32);

}


////////////////////////////////////////////////////////////////////////
// Tests 9 to 15 share these buffers and helpers (4 clusters, 4 lanes) //
////////////////////////////////////////////////////////////////////////

// The same data seen with every element width
typedef union {
  uint8_t  b[16384];
  uint16_t h[8192];
  uint32_t w[4096];
  uint64_t d[2048];
} rs_buf_t;

static rs_buf_t RA    __attribute__((aligned(128))); // operand A
static rs_buf_t RB    __attribute__((aligned(128))); // operand B
static rs_buf_t REXP  __attribute__((aligned(128))); // expected result
static rs_buf_t REXP2 __attribute__((aligned(128))); // second expected result
static rs_buf_t RMEM  __attribute__((aligned(128))); // written by vector stores

#ifndef RS_HOST_MODEL
#define RS_FENCE()           asm volatile("fence" ::: "memory")
#define RS_LD(ew, vd, ptr)   asm volatile("vle" #ew ".v " #vd ", (%0)" :: "r"(ptr) : "memory")
#define RS_ST(ew, vs, ptr)   asm volatile("vse" #ew ".v " #vs ", (%0)" :: "r"(ptr) : "memory")
#define RS_VV(op, vd, a, b)  asm volatile(#op ".vv " #vd ", " #a ", " #b)
#define RS_VX(op, vd, a, x)  asm volatile(#op ".vx " #vd ", " #a ", %0" :: "r"(x))
// Tail undisturbed: the elements after vl must keep their value
#define RS_VSET_TU(n, ew, lm) asm volatile("vsetvli zero, %0, " #ew ", " #lm ", tu, mu" :: "r"((uint64_t)(n)))
#endif

// Every 16-bit word is different, so that misplaced data is always detected
static void rs_init(void) {
  for (int i = 0; i < 8192; i++) {
    RA.h[i] = (uint16_t)(0x8000 + 3*i);
    RB.h[i] = (uint16_t)(0x9001 + 5*i);
  }
}

// Expected sum with element type f (b, h, w or d)
#define RS_SUM(dst, f, n) for (int i = 0; i < (n); i++) dst.f[i] = RA.f[i] + RB.f[i]

// Load with width A, reshuffle to width B, reshuffle back to width A.
// Compares both operands and the sum after each reshuffle.
#define RS_PAIR(c1, c2, c3, c4, c5, c6, lm, ra, rb, rs, ewa, ea, fa, na, CMPA, eb, fb, nb, CMPB) \
  {                                                                                             \
    RS_SUM(REXP, fb, nb);                                                                       \
    RS_SUM(REXP2, fa, na);                                                                      \
    RS_FENCE();                                                                                 \
    VSET(na, ea, lm);                                                                           \
    RS_LD(ewa, ra, RA.b);                                                                       \
    RS_LD(ewa, rb, RB.b);                                                                       \
    RS_VV(vadd, rs, ra, rb);                                                                    \
    VSET(nb, eb, lm);                                                                           \
    RS_VV(vadd, rs, ra, rb);                                                                    \
    CMPB(c1, ra, RA.fb);                                                                        \
    CMPB(c2, rb, RB.fb);                                                                        \
    CMPB(c3, rs, REXP.fb);                                                                      \
    VSET(na, ea, lm);                                                                           \
    RS_VV(vadd, rs, ra, rb);                                                                    \
    CMPA(c4, ra, RA.fa);                                                                        \
    CMPA(c5, rb, RB.fa);                                                                        \
    CMPA(c6, rs, REXP2.fa);                                                                     \
  }

// All six pairs of element widths in both directions, on one full register
void TEST_RESHUFFLE_9(void) {
  RS_PAIR(49, 50, 51, 52, 53, 54, m1, v8, v10, v12,  8,  e8, b, 2048, LVCMP_U8,  e16, h, 1024, LVCMP_U16)
  RS_PAIR(55, 56, 57, 58, 59, 60, m1, v8, v10, v12,  8,  e8, b, 2048, LVCMP_U8,  e32, w,  512, LVCMP_U32)
  RS_PAIR(61, 62, 63, 64, 65, 66, m1, v8, v10, v12,  8,  e8, b, 2048, LVCMP_U8,  e64, d,  256, LVCMP_U64)
  RS_PAIR(67, 68, 69, 70, 71, 72, m1, v8, v10, v12, 16, e16, h, 1024, LVCMP_U16, e32, w,  512, LVCMP_U32)
  RS_PAIR(73, 74, 75, 76, 77, 78, m1, v8, v10, v12, 16, e16, h, 1024, LVCMP_U16, e64, d,  256, LVCMP_U64)
  RS_PAIR(79, 80, 81, 82, 83, 84, m1, v8, v10, v12, 32, e32, w,  512, LVCMP_U32, e64, d,  256, LVCMP_U64)
}

// LMUL = 4, four full registers per group
void TEST_RESHUFFLE_10(void) {
  RS_PAIR(85, 86, 87, 88, 89, 90, m4, v8, v12, v16, 16, e16, h, 4096, LVCMP_U16, e64, d, 1024, LVCMP_U64)
}

// Only one of the two source operands has the wrong layout
void TEST_RESHUFFLE_11(void) {
  RS_SUM(REXP, d, 256);
  for (int i = 0; i < 256; i++) REXP2.d[i] = RA.d[i] + RA.d[i];
  RS_FENCE();

  // Only vs2
  VSET(2048, e8, m1);
  RS_LD(8, v8, RA.b);
  VSET(256, e64, m1);
  RS_LD(64, v10, RB.b);
  RS_VV(vadd, v12, v8, v10);
  LVCMP_U64(91, v8,  RA.d);
  LVCMP_U64(92, v12, REXP.d);

  // Only vs1
  VSET(2048, e8, m1);
  RS_LD(8, v10, RB.b);
  VSET(256, e64, m1);
  RS_VV(vadd, v12, v8, v10);
  LVCMP_U64(93, v10, RB.d);
  LVCMP_U64(94, v12, REXP.d);

  // The same register used for both sources
  VSET(2048, e8, m1);
  RS_LD(8, v8, RA.b);
  VSET(256, e64, m1);
  RS_VV(vadd, v12, v8, v8);
  LVCMP_U64(95, v8,  RA.d);
  LVCMP_U64(96, v12, REXP2.d);
}

// Partly overwritten destination: the elements after vl must be preserved
void TEST_RESHUFFLE_12(void) {
  // One register, 100 of 256 elements are written
  for (int i = 0; i < 256; i++) REXP.d[i]  = (i < 100) ? RA.d[i] + RB.d[i] : RB.d[i];
  // Two registers, 300 of 512 elements are written
  for (int i = 0; i < 512; i++) REXP2.d[i] = (i < 300) ? RA.d[i] + RB.d[i] : RB.d[i];
  RS_FENCE();

  VSET(256, e64, m1);
  RS_LD(64, v8,  RA.b);
  RS_LD(64, v10, RB.b);
  VSET(2048, e8, m1);
  RS_LD(8, v12, RB.b);
  RS_VSET_TU(100, e64, m1);
  RS_VV(vadd, v12, v8, v10);
  VSET(256, e64, m1);
  LVCMP_U64(97, v12, REXP.d);

  VSET(512, e64, m2);
  RS_LD(64, v8,  RA.b);
  RS_LD(64, v10, RB.b);
  VSET(4096, e8, m2);
  RS_LD(8, v12, RB.b);
  RS_VSET_TU(300, e64, m2);
  RS_VV(vadd, v12, v8, v10);
  VSET(512, e64, m2);
  LVCMP_U64(98, v12, REXP2.d);
}

// Other instructions: vector-scalar, multiplication, and vmacc, which also reads vd
void TEST_RESHUFFLE_13(void) {
  const uint32_t x = 0x01234567;

  for (int i = 0; i < 512; i++) REXP.w[i]  = RA.w[i] + x;
  for (int i = 0; i < 512; i++) REXP2.w[i] = RA.w[i] * RB.w[i];
  RS_FENCE();

  VSET(2048, e8, m1);
  RS_LD(8, v8,  RA.b);
  RS_LD(8, v10, RB.b);
  VSET(512, e32, m1);
  RS_VX(vadd, v12, v8, x);
  RS_VV(vmul, v14, v8, v10);
  LVCMP_U32(99,  v12, REXP.w);
  LVCMP_U32(100, v14, REXP2.w);

  // vd = vd + vs1 * vs2 on 200 of 512 elements
  for (int i = 0; i < 512; i++)
    REXP.w[i] = (i < 200) ? RB.w[i] + RA.w[i] * RB.w[i] : RB.w[i];
  RS_FENCE();
  VSET(2048, e8, m1);
  RS_LD(8, v8,  RA.b);
  RS_LD(8, v10, RB.b);
  RS_LD(8, v12, RB.b);
  RS_VSET_TU(200, e32, m1);
  RS_VV(vmacc, v12, v8, v10);
  VSET(512, e32, m1);
  LVCMP_U32(101, v12, REXP.w);
}

// Normal loads and stores directly before and after a reshuffle, without a fence.
// LMUL stays constant, since reducing it makes the dispatcher wait until Ara is idle.
void TEST_RESHUFFLE_14(void) {
  RS_SUM(REXP, d, 256);
  RS_SUM(REXP2, b, 2048);
  RS_FENCE();

  VSET(2048, e8, m1);
  RS_LD(8, v8,  RA.b);
  RS_LD(8, v10, RB.b);
  RS_FENCE();

  // Before: one store and four loads, then the reshuffle of v8 and v10
  RS_ST(8, v8, RMEM.b);
  VSET(256, e64, m1);
  RS_LD(64, v20, &RA.d[256]);
  RS_LD(64, v21, &RA.d[512]);
  RS_LD(64, v22, &RA.d[768]);
  RS_LD(64, v23, &RA.d[1024]);
  RS_VV(vadd, v12, v8, v10);
  LVCMP_U64(102, v8,  RA.d);
  LVCMP_U64(103, v10, RB.d);
  LVCMP_U64(104, v12, REXP.d);
  LVCMP_U64(105, v20, (&RA.d[256]));
  LVCMP_U64(106, v21, (&RA.d[512]));
  LVCMP_U64(107, v22, (&RA.d[768]));
  LVCMP_U64(108, v23, (&RA.d[1024]));
  RS_FENCE();
  RS_LD(64, v24, RMEM.b);
  LVCMP_U64(109, v24, RA.d);

  // After: the reshuffle back to 8 bits, then a store and a load
  VSET(2048, e8, m1);
  RS_VV(vadd, v12, v8, v10);
  RS_ST(8, v12, RMEM.b);
  RS_LD(8, v20, &RB.b[2048]);
  LVCMP_U8(110, v12, REXP2.b);
  LVCMP_U8(111, v20, (&RB.b[2048]));
  RS_FENCE();
  RS_LD(8, v24, RMEM.b);
  LVCMP_U8(112, v24, REXP2.b);
}

// Corner cases of the mismatch detection in the dispatcher.
// Reading the RTL suggests that some of these may fail. Set to 0 to skip them.
#define RS_CORNER_CASES 1

void TEST_RESHUFFLE_15(void) {
  // a) Group with mixed widths, the first register already has the right one
  RS_SUM(REXP, d, 512);
  RS_FENCE();
  VSET(512, e64, m2);
  RS_LD(64, v10, RB.b);
  VSET(256, e64, m1);
  RS_LD(64, v8, RA.b);
  VSET(2048, e8, m1);
  RS_LD(8, v9, &RA.b[2048]);
  VSET(512, e64, m2);
  RS_VV(vadd, v12, v8, v10);
  LVCMP_U64(113, v12, REXP.d);

  // b) Group with mixed widths, the second register already has the right one
  VSET(2048, e8, m1);
  RS_LD(8, v8, RA.b);
  VSET(256, e64, m1);
  RS_LD(64, v9, &RA.b[2048]);
  VSET(512, e64, m2);
  RS_VV(vadd, v12, v8, v10);
  LVCMP_U64(114, v12, REXP.d);

  // c) LMUL = 2, but vl covers exactly the first register of the destination group
  for (int i = 0; i < 512; i++) REXP2.d[i] = (i < 256) ? RA.d[i] + RB.d[i] : RB.d[i];
  RS_FENCE();
  VSET(512, e64, m2);
  RS_LD(64, v8, RA.b);
  VSET(4096, e8, m2);
  RS_LD(8, v12, RB.b);
  RS_VSET_TU(256, e64, m2);
  RS_VV(vadd, v12, v8, v10);
  VSET(512, e64, m2);
  LVCMP_U64(115, v12, REXP2.d);

  // d) vmacc on a full register: vd is overwritten completely, but it is also a source
  for (int i = 0; i < 512; i++) REXP.w[i] = RB.w[i] + RA.w[i] * RB.w[i];
  RS_FENCE();
  VSET(512, e32, m1);
  RS_LD(32, v8,  RA.b);
  RS_LD(32, v10, RB.b);
  VSET(2048, e8, m1);
  RS_LD(8, v12, RB.b);
  VSET(512, e32, m1);
  RS_VV(vmacc, v12, v8, v10);
  LVCMP_U32(116, v12, REXP.w);
}


int main(void) {
  INIT_CHECK();
  enable_vec();

  TEST_RESHUFFLE_1();
  TEST_RESHUFFLE_2();
  TEST_RESHUFFLE_3();
  TEST_RESHUFFLE_4();
  TEST_RESHUFFLE_5();
  TEST_RESHUFFLE_6();
  TEST_RESHUFFLE_7();
  TEST_RESHUFFLE_8();

  rs_init();
  TEST_RESHUFFLE_9();
  TEST_RESHUFFLE_10();
  TEST_RESHUFFLE_11();
  TEST_RESHUFFLE_12();
  TEST_RESHUFFLE_13();
  TEST_RESHUFFLE_14();
#if RS_CORNER_CASES
  TEST_RESHUFFLE_15();
#endif

  EXIT_CHECK();
}