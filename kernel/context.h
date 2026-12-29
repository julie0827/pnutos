#pragma once

#include "context_offsets.h"

#include <stddef.h>
#include <stdint.h>

struct context {
  uint64_t ra;
  uint64_t sp;

  uint64_t s0;
  uint64_t s1;
  uint64_t s2;
  uint64_t s3;
  uint64_t s4;
  uint64_t s5;
  uint64_t s6;
  uint64_t s7;
  uint64_t s8;
  uint64_t s9;
  uint64_t s10;
  uint64_t s11;
};

void context_switch(struct context *old, const struct context *new);

static_assert(offsetof(struct context, ra) == CTX_RA);
static_assert(offsetof(struct context, sp) == CTX_SP);

static_assert(offsetof(struct context, s0) == CTX_S0);
static_assert(offsetof(struct context, s1) == CTX_S1);
static_assert(offsetof(struct context, s2) == CTX_S2);
static_assert(offsetof(struct context, s3) == CTX_S3);
static_assert(offsetof(struct context, s4) == CTX_S4);
static_assert(offsetof(struct context, s5) == CTX_S5);
static_assert(offsetof(struct context, s6) == CTX_S6);
static_assert(offsetof(struct context, s7) == CTX_S7);
static_assert(offsetof(struct context, s8) == CTX_S8);
static_assert(offsetof(struct context, s9) == CTX_S9);
static_assert(offsetof(struct context, s10) == CTX_S10);
static_assert(offsetof(struct context, s11) == CTX_S11);
