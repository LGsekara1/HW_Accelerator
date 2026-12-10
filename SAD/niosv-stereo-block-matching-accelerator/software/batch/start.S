.section .reset,"ax",@progbits
.globl _start
_start:
    la sp,__stack_top
    la t0,__bss_start
    la t1,__bss_end
1:  beq t0,t1,2f
    sw zero,0(t0)
    addi t0,t0,4
    j 1b
2:  call usb_main
3:  j 3b

#ifdef SAD2_NATIVE
/* GCC may lower non-power-of-two slot arithmetic to __mulsi3. Some
 * ESP toolchains ship only compressed libgcc, which Nios V/m cannot run. */
.section .text,"ax",@progbits
.globl __mulsi3
.type __mulsi3,@function
__mulsi3:
    mv t0,a0
    li a0,0
1:  andi t1,a1,1
    beqz t1,2f
    add a0,a0,t0
2:  srli a1,a1,1
    slli t0,t0,1
    bnez a1,1b
    ret
.size __mulsi3,.-__mulsi3
#endif
