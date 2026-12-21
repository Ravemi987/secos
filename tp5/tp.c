/* GPLv2 (c) Airbus */
#include <debug.h>
#include <intr.h>
#include <string.h>

void syscall_isr() {
   asm volatile (
      "leave ; pusha        \n"
      "mov %esp, %eax      \n"
      "call syscall_handler \n"
      "popa ; iret"
      );
}

// Tourne en ring 0
void __regparm__(1) syscall_handler(int_ctx_t *ctx) {
   char *addr = (char *)ctx->gpr.esi.raw;

   if ((uint32_t)addr < 0x300000) {
      debug("SYSCALL DENIED: invalid user address %p\n", (void *)addr);
      return;
   }

   debug("SYSCALL str = %s\n", addr);
}

// Valeur de ESI contrôlée par l'utilisée (ring 3)
void userland() {
   char *msg = "Hello from ring 3";
   asm volatile (
      "mov %0, %%esi\n"
      "int $48\n"
      ::"r" (msg)
      : "esi", "memory"
   );
   while(1);
}

void tp() {
   // ################### CODE TP2 ####################

   idt_reg_t idtr;
	get_idtr(idtr);
	build_int_desc(&idtr.desc[48], gdt_krn_seg_sel(1), (offset_t)syscall_isr);
   idtr.desc[48].dpl = 3; // autoriser l'appel de l'interruption avec un RPL à 3
   idtr.desc[48].p = 1; // pour etre sur

   // ################### CODE TP3 ####################

   // Initialisation nouvelle gdt
   static seg_desc_t my_gdt[7] __attribute__((aligned(8))) = {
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
      }},

      {{0}}
   };

   // Utilisation de la nouvelle gdt
   gdt_reg_t new_gdtr;
   new_gdtr.limit = (sizeof(my_gdt)) - 1;
   new_gdtr.desc = my_gdt;
   new_gdtr.addr = (offset_t)my_gdt;

   set_gdtr(new_gdtr);

   // Index : (5 << 3) | 3 = 0x2B
   uint32_t d3_sel = (5 << 3) | 3; // sélecteur de données ring 3
   uint32_t c3_sel = (4 << 3) | 3;

   set_ds(d3_sel);
   set_es(d3_sel);
   set_fs(d3_sel);
   set_gs(d3_sel);

   uint32_t user_ss = d3_sel;
   uint32_t user_esp = 0x200000;
   uint32_t user_cs = c3_sel;
   uint32_t user_eip = (uint32_t)userland;
   uint32_t eflags;

   // Gestion du TSS
   uint32_t d0_sel = (2 << 3); // sélecteur de données Ring 0 (indice 2 de la gdt) 

   static tss_t tss;
   memset(&tss, 0, sizeof(tss));
   tss.s0.ss = d0_sel;
   tss.s0.esp = get_ebp(); 

   uint32_t tss_base = (uint32_t)&tss;
   uint32_t tss_limit = (sizeof(tss_t) - 1);

   my_gdt[6].base_1 = tss_base & 0xFFFF;
   my_gdt[6].base_2 = (tss_base >> 16) & 0xFF;
   my_gdt[6].base_3 = (tss_base >> 24) & 0xFF;
   my_gdt[6].limit_1 = tss_limit & 0xFFFF;
   my_gdt[6].limit_2 = (tss_limit >> 16) & 0xF;
   my_gdt[6].type = 0x9;
   my_gdt[6].p = 1;

   set_tr(6 << 3); // indice 6, sélecteur du TSS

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
