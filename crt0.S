/* Minimal Cortex-M0+ startup code for RP2040, written from scratch rather
 * than adapted from the Pico SDK's own pico_crt0/crt0.S - that file also
 * handles RP2350 generalization, debugger-reset-via-bootrom support, and
 * picobin/binary_info headers, none of which this project needs. This is
 * just: the vector table boot2 jumps into (see linker/pico_board.ld's
 * comment on the boot sequence), copy .data from flash to RAM, zero .bss,
 * call main(). No interrupts are used yet, so every exception/IRQ vector
 * besides Reset points at a plain infinite loop - if one ever fires
 * unexpectedly, we want a hung LED-less board, not a jump into garbage.
 */

.syntax unified
.cpu cortex-m0plus
.thumb

.section .vectors, "ax"
.align 2
.global __vectors
__vectors:
.word __StackTop           /* initial SP */
.word Reset_Handler
.word Default_Handler      /* NMI */
.word Default_Handler      /* HardFault */
.word 0                    /* Reserved */
.word 0                    /* Reserved */
.word 0                    /* Reserved */
.word 0                    /* Reserved */
.word 0                    /* Reserved */
.word 0                    /* Reserved */
.word 0                    /* Reserved */
.word Default_Handler      /* SVCall */
.word 0                    /* Reserved */
.word 0                    /* Reserved */
.word Default_Handler      /* PendSV */
.word Default_Handler      /* SysTick */
/* No external IRQ vectors - nothing enables an IRQ yet. */

.section .text
.thumb_func
.global Reset_Handler
Reset_Handler:
    /* Copy .data from flash (__etext) to RAM (__data_start__..__data_end__) */
    ldr r1, =__etext
    ldr r2, =__data_start__
    ldr r3, =__data_end__
copy_data_loop:
    cmp r2, r3
    bhs copy_data_done
    ldr r0, [r1]
    str r0, [r2]
    adds r1, r1, #4
    adds r2, r2, #4
    b copy_data_loop
copy_data_done:

    /* Zero .bss */
    ldr r2, =__bss_start__
    ldr r3, =__bss_end__
    movs r0, #0
zero_bss_loop:
    cmp r2, r3
    bhs zero_bss_done
    str r0, [r2]
    adds r2, r2, #4
    b zero_bss_loop
zero_bss_done:

    bl main

hang:
    b hang

.thumb_func
.global Default_Handler
Default_Handler:
    b Default_Handler

.end
