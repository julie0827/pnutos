#define FRAME_SIZE (14 * 8)
#define SAVED_REGS s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11
#define TEST_VALUE 100
#define CLOBBER_VALUE 200

.section .text
.global context_test_regs
.global context_test_clobber_regs

context_test_regs:
    addi sp, sp, -FRAME_SIZE

    sd ra, 0(sp)

    .set offset, 8
    .irp reg, SAVED_REGS
        sd \reg, offset(sp)
        .set offset, offset + 8
    .endr

    .set val, TEST_VALUE
    .irp reg, SAVED_REGS
        li \reg, val
        .set val, val + 1
    .endr

    call context_switch

    .set val, TEST_VALUE
    .irp reg, SAVED_REGS
        li t0, val
        bne \reg, t0, fail
        .set val, val + 1
    .endr

    li a0, 1
    j restore

fail:
    li a0, 0

restore:
    ld ra, 0(sp)

    .set offset, 8
    .irp reg, SAVED_REGS
        ld \reg, offset(sp)
        .set offset, offset + 8
    .endr

    addi sp, sp, FRAME_SIZE
    ret

context_test_clobber_regs:
    .set val, CLOBBER_VALUE
    .irp reg, SAVED_REGS
        li \reg, val
        .set val, val + 1
    .endr

    mv t0, a0
    mv a0, a1
    mv a1, t0

    tail context_switch
