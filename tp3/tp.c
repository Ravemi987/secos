/* GPLv2 (c) Airbus */
#include <debug.h>
#include <segmem.h>

void bp_handler(void) {}

void userland() {
   asm volatile ("mov %eax, %cr0");
}

void tp() {
   // Initialisation nouvelle gdt
   static seg_desc_t my_gdt[6] __attribute__((aligned(8))) = {
      // Indice 0 : NULL descriptor
      {{0}},

      // Indice 1 : Code 32 bits, Flat, Ring 0, RX
      {{
         .limit_1 = 0xFFFF,
         .limit_2 = 0xF,
         .base_1 = 0,
         .base_2 = 0,
         .base_3 = 0,
         .type = 0xA,  // Executable=1, Conforming=0, Readable=1, Accessed=0
         .s = 1,
         .dpl = 0,
         .p = 1,
         .avl = 0,
         .l = 0,
         .d = 1,
         .g = 1
      }},

      // Indice 2 : Données, 32 bits, Flat, Ring 0, RW
      {{
         .limit_1 = 0xFFFF,
         .limit_2 = 0xF,
         .base_1 = 0,
         .base_2 = 0,
         .base_3 = 0,
         .type = 0x2,  // Executable=0, Conforming=0, Readable=1, Accessed=0
         .s = 1,
         .dpl = 0,
         .p = 1,
         .avl = 0,
         .l = 0,
         .d = 1,
         .g = 1
      }},

      // Indice 3 : Données, 32 bits, Ring 0, RW, limite 32 octets
      {{
         .limit_1 = 0x1F, // 31 = limite - 1
         .limit_2 = 0,
         .base_1 = 0x0000,
         .base_2 = 0x60,
         .base_3 = 0x00,
         .type = 0x2,  // Executable=0, Conforming=0, Readable=1, Accessed=0
         .s = 1,
         .dpl = 0,
         .p = 1,
         .avl = 0,
         .l = 0,
         .d = 1,
         .g = 0
      }},

      // Indice 4 : Code, 32 bits, Flat, Ring 3, RX
      {{
         .limit_1 = 0xFFFF,
         .limit_2 = 0xF,
         .base_1 = 0,
         .base_2 = 0,
         .base_3 = 0,
         .type = 0xA,  // Executable=0, Conforming=0, Readable=1, Accessed=0
         .s = 1,
         .dpl = 3,
         .p = 1,
         .avl = 0,
         .l = 0,
         .d = 1,
         .g = 1
      }},

      // Indice 5 : Données, 32 bits, Ring 3, RW
      {{
         .limit_1 = 0xFFFF, // 31 = limite - 1
         .limit_2 = 0xF,
         .base_1 = 0,
         .base_2 = 0,
         .base_3 = 0,
         .type = 0x2,  // Executable=0, Conforming=0, Readable=1, Accessed=0
         .s = 1,
         .dpl = 3,
         .p = 1,
         .avl = 0,
         .l = 0,
         .d = 1,
         .g = 1
      }}
   };

   // Utilisation de la nouvelle gdt
   gdt_reg_t new_gdtr;
   new_gdtr.limit = (sizeof(my_gdt)) - 1;
   new_gdtr.desc = my_gdt;
   new_gdtr.addr = (offset_t)my_gdt;

   set_gdtr(new_gdtr);

   // Index : (5 << 3) | 3 = 0x2B
   set_ds(0x2B);
   set_es(0x2B);
   set_fs(0x2B);
   set_gs(0x2B);

   uint32_t user_ss = 0x2B;
   uint32_t user_esp = 0x200000;
   uint32_t user_cs = (4 << 3) | 3;
   uint32_t user_eip = (uint32_t)userland;
   uint32_t eflags;

   __asm__ volatile("pushfl ; popl %0" : "=r"(eflags));

   __asm__ volatile(
      "pushl %0\n"
      "pushl %1\n"
      "pushl %2\n"
      "pushl %3\n"
      "pushl %4\n"
      "iret\n"
      :
      : "r"(user_ss), "r"(user_esp), "r"(eflags), "r"(user_cs), "r"(user_eip)
      : "memory"
   );
}
