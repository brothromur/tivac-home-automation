/*============================================================================
 * cpu.h  -  Enable / disable interrupts in a way that compiles on
 *           Keil (ARMCC 5 and ARMClang 6), TI CCS and GCC.
 *===========================================================================*/
#ifndef CPU_H
#define CPU_H

#if defined(__TI_COMPILER_VERSION__)          /* TI ARM compiler (CCS)      */
    #define CPU_ENABLE_IRQ()   __asm(" cpsie i")
    #define CPU_DISABLE_IRQ()  __asm(" cpsid i")
#elif defined(__CC_ARM)                       /* Keil ARMCC v5              */
    #define CPU_ENABLE_IRQ()   __enable_irq()
    #define CPU_DISABLE_IRQ()  __disable_irq()
#elif defined(__arm__) || defined(__thumb__)  /* ARMClang v6 / arm-gcc      */
    #define CPU_ENABLE_IRQ()   __asm volatile ("cpsie i" ::: "memory")
    #define CPU_DISABLE_IRQ()  __asm volatile ("cpsid i" ::: "memory")
#else                                         /* PC build (unit tests only) */
    #define CPU_ENABLE_IRQ()   ((void)0)
    #define CPU_DISABLE_IRQ()  ((void)0)
#endif

#endif /* CPU_H */
