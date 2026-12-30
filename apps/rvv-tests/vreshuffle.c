// Copyright 2026 ETH Zurich and University of Bologna.
// Solderpad Hardware License, Version 0.51, see LICENSE for details.
// SPDX-License-Identifier: SHL-0.51
//
// Author: Luca Caballero Cusin <lcaballero@ethz.ch>

#include "vector_macros.h"
#include "long_array.h"


// EW8 to EW64 to EW8
void TEST_RESHUFFLE_1(void) {

  // // Load with eew = 8
  // VSET(16, e8, m1);
  // VLOAD_8(v1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
  // VLOAD_8(v2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
  // asm volatile("vadd.vv v3, v1, v2");

  // Gets wrong value if arrays arent initialized like this
  // probably a race condition somewhere

  static const uint8_t A8[16] __attribute__((aligned(128))) =
    {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
  static const uint8_t B8[16] __attribute__((aligned(128))) =
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

  VSET(16, e8, m1);
  asm volatile("vle8.v v1, (%0)" ::"r"(A8));
  asm volatile("vle8.v v2, (%0)" ::"r"(B8));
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
  VCMP_U8(10, v1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
  VCMP_U8(11, v2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
  VCMP_U8(12, v3, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17);

}


// EW16 to EW64 to EW16, full registers, index encoded
void TEST_RESHUFFLE_3(void) {

  static uint16_t A16[1024]   __attribute__((aligned(128)));
  static uint16_t B16[1024]   __attribute__((aligned(128)));
  static uint16_t SUM16[1024] __attribute__((aligned(128)));

  static uint64_t A64[256]   __attribute__((aligned(128)));
  static uint64_t B64[256]   __attribute__((aligned(128)));
  static uint64_t SUM64[256] __attribute__((aligned(128)));

  for (int i = 0; i < 1024; i++) {
    A16[i]   = 0x8000 + 3*i;
    B16[i]   = 0x9001 + 5*i;
    SUM16[i] = A16[i] + B16[i];
  }
  for (int i = 0; i < 256; i++) {
    A64[i]   = ((uint64_t)A16[4*i + 3] << 48) | ((uint64_t)A16[4*i + 2] << 32) |
               ((uint64_t)A16[4*i + 1] << 16) | A16[4*i];
    B64[i]   = ((uint64_t)B16[4*i + 3] << 48) | ((uint64_t)B16[4*i + 2] << 32) |
               ((uint64_t)B16[4*i + 1] << 16) | B16[4*i];
    SUM64[i] = A64[i] + B64[i];
  }

  VSET(1024, e16, m1);
  asm volatile("vle16.v v1, (%0)" ::"r"(&A16[0]));
  asm volatile("vle16.v v2, (%0)" ::"r"(&B16[0]));
  asm volatile("vadd.vv v3, v1, v2");

  VSET(256, e64, m1);
  asm volatile("vadd.vv v3, v1, v2");
  LVCMP_U64(13, v1, A64);
  LVCMP_U64(14, v2, B64);
  LVCMP_U64(15, v3, SUM64);

  VSET(1024, e16, m1);
  asm volatile("vadd.vv v3, v1, v2");
  LVCMP_U16(16, v1, A16);
  LVCMP_U16(17, v2, B16);
  LVCMP_U16(18, v3, SUM16);
}

// EW16 to EW32 to EW16, full registers, index encoded
void TEST_RESHUFFLE_4(void) {

  static uint16_t A16[1024]   __attribute__((aligned(128)));
  static uint16_t B16[1024]   __attribute__((aligned(128)));
  static uint16_t SUM16[1024] __attribute__((aligned(128)));

  static uint32_t A32[512]   __attribute__((aligned(128)));
  static uint32_t B32[512]   __attribute__((aligned(128)));
  static uint32_t SUM32[512] __attribute__((aligned(128)));

  for (int i = 0; i < 1024; i++) {
    A16[i]   = 0x8000 + 3*i;
    B16[i]   = 0x9001 + 5*i;
    SUM16[i] = A16[i] + B16[i];
  }
  for (int i = 0; i < 512; i++) {
    A32[i]   = ((uint32_t)A16[2*i + 1] << 16) | A16[2*i];
    B32[i]   = ((uint32_t)B16[2*i + 1] << 16) | B16[2*i];
    SUM32[i] = A32[i] + B32[i];
  }

  VSET(1024, e16, m1);
  asm volatile("vle16.v v1, (%0)" ::"r"(&A16[0]));
  asm volatile("vle16.v v2, (%0)" ::"r"(&B16[0]));
  asm volatile("vadd.vv v3, v1, v2");

  VSET(512, e32, m1);
  asm volatile("vadd.vv v3, v1, v2");
  LVCMP_U32(19, v1, A32);
  LVCMP_U32(20, v2, B32);
  LVCMP_U32(21, v3, SUM32);

  VSET(1024, e16, m1);
  asm volatile("vadd.vv v3, v1, v2");
  LVCMP_U16(22, v1, A16);
  LVCMP_U16(23, v2, B16);
  LVCMP_U16(24, v3, SUM16);
}

// EW8 to EW32 to EW8, full registers, index encoded
void TEST_RESHUFFLE_5(void) {

  static uint8_t A8[2048]   __attribute__((aligned(128)));
  static uint8_t B8[2048]   __attribute__((aligned(128)));
  static uint8_t SUM8[2048] __attribute__((aligned(128)));

  static uint32_t A32[512]   __attribute__((aligned(128)));
  static uint32_t B32[512]   __attribute__((aligned(128)));
  static uint32_t SUM32[512] __attribute__((aligned(128)));

  for (int i = 0; i < 2048; i++) {
    A8[i]   = i % 251;
    B8[i]   = (3*i + 1) % 251;
    SUM8[i] = A8[i] + B8[i];
  }
  for (int i = 0; i < 512; i++) {
    A32[i]   = ((uint32_t)A8[4*i + 3] << 24) | ((uint32_t)A8[4*i + 2] << 16) |
               ((uint32_t)A8[4*i + 1] << 8) | A8[4*i];
    B32[i]   = ((uint32_t)B8[4*i + 3] << 24) | ((uint32_t)B8[4*i + 2] << 16) |
               ((uint32_t)B8[4*i + 1] << 8) | B8[4*i];
    SUM32[i] = A32[i] + B32[i];
  }

  VSET(2048, e8, m1);
  asm volatile("vle8.v v1, (%0)" ::"r"(&A8[0]));
  asm volatile("vle8.v v2, (%0)" ::"r"(&B8[0]));
  asm volatile("vadd.vv v3, v1, v2");

  VSET(512, e32, m1);
  asm volatile("vadd.vv v3, v1, v2");
  LVCMP_U32(25, v1, A32);
  LVCMP_U32(26, v2, B32);
  LVCMP_U32(27, v3, SUM32);

  VSET(2048, e8, m1);
  asm volatile("vadd.vv v3, v1, v2");
  LVCMP_U8(28, v1, A8);
  LVCMP_U8(29, v2, B8);
  LVCMP_U8(30, v3, SUM8);
}

// Length isn't multiple of 2
void TEST_RESHUFFLE_6(void) {

  VSET(30, e8, m1);
  VLOAD_8(v1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
  VLOAD_8(v2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
  asm volatile("vadd.vv v3, v1, v2");

  VSET(2, e64, m1);
  asm volatile("vadd.vv v4, v1, v2");
  VCMP_U64(31, v1, 0x0807060504030201, 0x010F0E0D0C0B0A09);
  VCMP_U64(32, v2, 0x0101010101010101, 0x0101010101010101);
  VCMP_U64(33, v4, 0x0908070605040302, 0x02100F0E0D0C0B0A);

  VSET(30, e8, m1);
  asm volatile("vadd.vv v4, v1, v2");
  VCMP_U8(34, v1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
  VCMP_U8(35, v2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
  VCMP_U8(36, v4, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);

}

// Only one source operand has the wrong layout
void TEST_RESHUFFLE_7(void) {

  VSET(16, e8, m1);
  VLOAD_8(v1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);

  VSET(4, e32, m1);
  VLOAD_32(v2, 0x01010101, 0x01010101, 0x01010101, 0x01010101);
  asm volatile("vadd.vv v3, v1, v2");
  VCMP_U32(37, v1, 0x04030201, 0x08070605, 0x0C0B0A09, 0x100F0E0D);
  VCMP_U32(38, v2, 0x01010101, 0x01010101, 0x01010101, 0x01010101);
  VCMP_U32(39, v3, 0x05040302, 0x09080706, 0x0D0C0B0A, 0x11100F0E);
}

// EW16 to EW8 to EW16, LMUL = 2, full registers, index encoded
void TEST_RESHUFFLE_8(void) {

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

  VSET(2048, e16, m2);
  asm volatile("vle16.v v0, (%0)" ::"r"(&IDX_A[0]));
  asm volatile("vle16.v v2, (%0)" ::"r"(&IDX_B[0]));
  asm volatile("vadd.vv v4, v0, v2");

  VSET(4096, e8, m2);
  asm volatile("vadd.vv v2, v0, v4");
  LVCMP_U8(40, v0, IDX_A8);
  LVCMP_U8(41, v4, IDX_SUM8);
  LVCMP_U8(42, v2, IDX_SUM8_2);

  VSET(2048, e16, m2);
  asm volatile("vadd.vv v4, v0, v2");
  LVCMP_U16(43, v0, IDX_A);
  LVCMP_U16(44, v2, IDX_SUM_2);
  LVCMP_U16(45, v4, IDX_SUM_3);

}

// EW32 to EW64 to EW32, LMUL = 8, full registers, index encoded
void TEST_RESHUFFLE_9(void) {

  static uint32_t A32[4096]   __attribute__((aligned(128)));
  static uint32_t B32[4096]   __attribute__((aligned(128)));
  static uint32_t SUM32[4096] __attribute__((aligned(128)));

  static uint64_t A64[2048]   __attribute__((aligned(128)));
  static uint64_t B64[2048]   __attribute__((aligned(128)));
  static uint64_t SUM64[2048] __attribute__((aligned(128)));

  // The MSBs are set so that the 64-bit sum has a carry between its two halves
  for (int i = 0; i < 4096; i++) {
    A32[i]   = 0x80000000u + (uint32_t)i;
    B32[i]   = 0x80000000u + (uint32_t)(3*i + 1);
    SUM32[i] = A32[i] + B32[i];
  }
  for (int i = 0; i < 2048; i++) {
    A64[i]   = ((uint64_t)A32[2*i + 1] << 32) | A32[2*i];
    B64[i]   = ((uint64_t)B32[2*i + 1] << 32) | B32[2*i];
    SUM64[i] = A64[i] + B64[i];
  }

  VSET(4096, e32, m8);
  asm volatile("vle32.v v8, (%0)" ::"r"(&A32[0]));
  asm volatile("vle32.v v16, (%0)" ::"r"(&B32[0]));
  asm volatile("vadd.vv v24, v8, v16");

  VSET(2048, e64, m8);
  asm volatile("vadd.vv v24, v8, v16");
  LVCMP_U64(46, v8, A64);
  LVCMP_U64(47, v16, B64);
  LVCMP_U64(48, v24, SUM64);

  VSET(4096, e32, m8);
  asm volatile("vadd.vv v24, v8, v16");
  LVCMP_U32(49, v8, A32);
  LVCMP_U32(50, v16, B32);
  LVCMP_U32(51, v24, SUM32);
}

// Destination with the wrong layout, only 300 of its 512 elements are overwritten.
// The other elements must keep their value.
void TEST_RESHUFFLE_10(void) {

  static uint64_t A[512]   __attribute__((aligned(128)));
  static uint64_t B[512]   __attribute__((aligned(128)));
  static uint64_t OLD[512] __attribute__((aligned(128)));
  static uint64_t EXP[512] __attribute__((aligned(128)));

  for (int i = 0; i < 512; i++) {
    A[i]   = i;
    B[i]   = 3*i + 1;
    OLD[i] = 0x0807060504030201 + i;
    EXP[i] = (i < 300) ? A[i] + B[i] : OLD[i];
  }

  VSET(512, e64, m2);
  asm volatile("vle64.v v8, (%0)" ::"r"(&A[0]));
  asm volatile("vle64.v v10, (%0)" ::"r"(&B[0]));

  VSET(4096, e8, m2);
  asm volatile("vle8.v v12, (%0)" ::"r"(&OLD[0]));

  // tu: the elements after vl are preserved
  asm volatile("vsetvli zero, %0, e64, m2, tu, ma" ::"r"(300));
  asm volatile("vadd.vv v12, v8, v10");

  VSET(512, e64, m2);
  LVCMP_U64(52, v12, EXP);
}

// Normal loads and stores directly before and after a reshuffle
void TEST_RESHUFFLE_11(void) {

  static uint64_t A[256]    __attribute__((aligned(128)));
  static uint64_t B[256]    __attribute__((aligned(128)));
  static uint64_t C[256]    __attribute__((aligned(128)));
  static uint64_t D[256]    __attribute__((aligned(128)));
  static uint64_t SUM[256]  __attribute__((aligned(128)));
  static uint64_t MEM1[256] __attribute__((aligned(128)));
  static uint64_t MEM2[256] __attribute__((aligned(128)));

  for (int i = 0; i < 256; i++) {
    A[i]   = 0x0807060504030201 + i;
    B[i]   = 3*i + 1;
    C[i]   = 5*i + 2;
    D[i]   = 7*i + 3;
    SUM[i] = A[i] + B[i];
  }

  VSET(2048, e8, m1);
  asm volatile("vle8.v v1, (%0)" ::"r"(&A[0]));
  asm volatile("vle8.v v2, (%0)" ::"r"(&B[0]));

  // Store and load, then the reshuffle of v1 and v2, then store and load
  asm volatile("vse8.v v1, (%0)" ::"r"(&MEM1[0]) : "memory");
  VSET(256, e64, m1);
  asm volatile("vle64.v v4, (%0)" ::"r"(&C[0]));
  asm volatile("vadd.vv v3, v1, v2");
  asm volatile("vse64.v v3, (%0)" ::"r"(&MEM2[0]) : "memory");
  asm volatile("vle64.v v5, (%0)" ::"r"(&D[0]));

  LVCMP_U64(53, v1, A);
  LVCMP_U64(54, v2, B);
  LVCMP_U64(55, v3, SUM);
  LVCMP_U64(56, v4, C);
  LVCMP_U64(57, v5, D);

  // Check the data written by the two stores
  asm volatile("fence" ::: "memory");
  asm volatile("vle64.v v6, (%0)" ::"r"(&MEM1[0]));
  asm volatile("vle64.v v7, (%0)" ::"r"(&MEM2[0]));
  LVCMP_U64(58, v6, A);
  LVCMP_U64(59, v7, SUM);
}

// vmacc also reads its destination. The destination has the wrong layout and is
// completely overwritten, but it must still be reshuffled first.
void TEST_RESHUFFLE_12(void) {

  static uint32_t A[512]   __attribute__((aligned(128)));
  static uint32_t B[512]   __attribute__((aligned(128)));
  static uint32_t OLD[512] __attribute__((aligned(128)));
  static uint32_t EXP[512] __attribute__((aligned(128)));

  for (int i = 0; i < 512; i++) {
    A[i]   = i;
    B[i]   = 3*i + 1;
    OLD[i] = 0x04030201 + i;
    EXP[i] = OLD[i] + A[i] * B[i];
  }

  VSET(512, e32, m1);
  asm volatile("vle32.v v1, (%0)" ::"r"(&A[0]));
  asm volatile("vle32.v v2, (%0)" ::"r"(&B[0]));

  VSET(2048, e8, m1);
  asm volatile("vle8.v v3, (%0)" ::"r"(&OLD[0]));

  // v3 = v3 + v1 * v2
  VSET(512, e32, m1);
  asm volatile("vmacc.vv v3, v1, v2");
  LVCMP_U32(60, v3, EXP);
}

// Tail undisturbed: only two elements of v3 are written, the rest must keep its data
void TEST_RESHUFFLE_13(void) {

  static uint64_t A[256]   __attribute__((aligned(128)));
  static uint64_t B[256]   __attribute__((aligned(128)));
  static uint64_t OLD[256] __attribute__((aligned(128)));
  static uint64_t EXP[256] __attribute__((aligned(128)));

  for (int i = 0; i < 256; i++) {
    A[i]   = i;
    B[i]   = 3*i + 1;
    OLD[i] = 0x0807060504030201 + i;
    EXP[i] = (i < 2) ? A[i] + B[i] : OLD[i];
  }

  VSET(256, e64, m1);
  asm volatile("vle64.v v1, (%0)" ::"r"(&A[0]));
  asm volatile("vle64.v v2, (%0)" ::"r"(&B[0]));

  VSET(2048, e8, m1);
  asm volatile("vle8.v v3, (%0)" ::"r"(&OLD[0]));

  asm volatile("vsetvli t0, %0, e64, m1, tu, mu" ::"r"(2) : "t0");
  asm volatile("vadd.vv v3, v1, v2");

  VSET(256, e64, m1);
  LVCMP_U64(61, v3, EXP);
}

// LMUL2 group where the second register already has the target width
void TEST_RESHUFFLE_14(void) {
  VSET(16, e32, m1);
  VLOAD_32(v5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
  VSET(16, e16, m1);
  VLOAD_16(v4, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);

  // Only v4 has to be converted
  VSET(4096, e32, m2);
  asm volatile("vadd.vi v8, v4, 0");

  VSET(8, e32, m1);
  VCMP_U32(62, v8, 0x00020001, 0x00040003, 0x00060005, 0x00080007,
                   0x000A0009, 0x000C000B, 0x000E000D, 0x0010000F);
  VSET(16, e32, m1);
  VCMP_U32(63, v9, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
}


// vd must be converted
void TEST_RESHUFFLE_POLICY(void) {
  long vl;

  // vd is also a source
  asm volatile("vsetvli %0, x0, e8, m1, tu, mu" : "=r"(vl));
  asm volatile("vid.v v1");
  asm volatile("vsetvli %0, x0, e16, m1, tu, mu" : "=r"(vl));
  asm volatile("vmv.v.i v2, 1");
  asm volatile("vmv.v.i v3, 1");
  asm volatile("vmacc.vv v1, v2, v3");
  VSET(8, e16, m1);
  VCMP_U16(62, v1, 0x0101, 0x0303, 0x0505, 0x0707, 0x0909, 0x0B0B, 0x0D0D, 0x0F0F);

  // All elements masked off
  asm volatile("vsetvli %0, x0, e8, m1, tu, mu" : "=r"(vl));
  asm volatile("vid.v v4");
  asm volatile("vmv.v.i v0, 0");
  asm volatile("vsetvli %0, x0, e16, m1, tu, mu" : "=r"(vl));
  asm volatile("vmv.v.i v5, 9");
  asm volatile("vadd.vi v4, v5, 1, v0.t");
  VSET(8, e16, m1);
  VCMP_U16(63, v4, 0x0100, 0x0302, 0x0504, 0x0706, 0x0908, 0x0B0A, 0x0D0C, 0x0F0E);

  // LMUL=2, only the first register is written
  asm volatile("vsetvli %0, x0, e8, m2, tu, mu" : "=r"(vl));
  asm volatile("vid.v v6");
  asm volatile("vsetvli %0, x0, e16, m1, tu, mu" : "=r"(vl));
  asm volatile("vsetvli x0, %0, e16, m2, tu, mu" :: "r"(vl));
  asm volatile("vmv.v.i v6, 7");
  VSET(8, e16, m1);
  VCMP_U16(64, v7, 0x0100, 0x0302, 0x0504, 0x0706, 0x0908, 0x0B0A, 0x0D0C, 0x0F0E);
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
  TEST_RESHUFFLE_9();
  TEST_RESHUFFLE_10();
  TEST_RESHUFFLE_11();
  TEST_RESHUFFLE_12();
  TEST_RESHUFFLE_13();
  TEST_RESHUFFLE_14();
  TEST_RESHUFFLE_POLICY();

  EXIT_CHECK();
}