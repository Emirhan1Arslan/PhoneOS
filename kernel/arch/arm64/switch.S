/*
 * PhoneOS - ARM64 Görev Bağlam Değiştirme
 * cpu_switch_to(prev, next)
 *
 * x0 = prev (struct task *)
 * x1 = next (struct task *)
 *
 * struct cpu_context layout (sched.h ile eşleşmeli):
 *   offset  0: x19
 *   offset  8: x20
 *   offset 16: x21
 *   offset 24: x22
 *   offset 32: x23
 *   offset 40: x24
 *   offset 48: x25
 *   offset 56: x26
 *   offset 64: x27
 *   offset 72: x28
 *   offset 80: fp (x29)
 *   offset 88: sp
 *   offset 96: pc
 */

.section ".text"
.global cpu_switch_to

cpu_switch_to:
    /* x0 = prev task pointer (struct task'ın başı = cpu_context'in başı) */
    /* x1 = next task pointer */

    /* ---- prev görevin bağlamını kaydet ---- */
    mov     x10, x0

    /* Callee-saved registerları kaydet (x19-x28, fp, sp, pc) */
    stp     x19, x20, [x10, #0]
    stp     x21, x22, [x10, #16]
    stp     x23, x24, [x10, #32]
    stp     x25, x26, [x10, #48]
    stp     x27, x28, [x10, #64]

    /* Frame pointer (x29) ve stack pointer */
    mov     x9, sp
    stp     x29, x9, [x10, #80]

    /* Return address (program counter) - bl ile çağrıldığında x30'da */
    str     x30, [x10, #96]

    /* ---- next görevin bağlamını yükle ---- */
    mov     x10, x1

    ldp     x19, x20, [x10, #0]
    ldp     x21, x22, [x10, #16]
    ldp     x23, x24, [x10, #32]
    ldp     x25, x26, [x10, #48]
    ldp     x27, x28, [x10, #64]

    ldp     x29, x9,  [x10, #80]    /* fp ve sp */
    mov     sp, x9

    ldr     x30, [x10, #96]         /* pc -> x30 (link register) */

    /* next görevin pc'sine dön */
    ret
