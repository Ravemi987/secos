/* GPLv2 (c) Airbus */
#include <debug.h>
#include <info.h>

extern info_t   *info;
extern uint32_t __kernel_start__;
extern uint32_t __kernel_end__;

void tp() {
   debug("kernel mem [0x%p - 0x%p]\n", &__kernel_start__, &__kernel_end__);
   debug("MBI flags 0x%x\n", info->mbi->flags);

   multiboot_memory_map_t* entry = (multiboot_memory_map_t*)info->mbi->mmap_addr;
   const char* type_str = "UNKNOWN";

   while((uint32_t)entry < (info->mbi->mmap_addr + info->mbi->mmap_length)) {
      switch (entry->type) {
         case MULTIBOOT_MEMORY_AVAILABLE:
            type_str = "MULTIBOOT_MEMORY_AVAILABLE";
            break;
         case MULTIBOOT_MEMORY_RESERVED:
            type_str = "MULTIBOOT_MEMORY_RESERVED";
            break;
         case MULTIBOOT_MEMORY_ACPI_RECLAIMABLE:
            type_str = "MULTIBOOT_MEMORY_ACPI_RECLAIMABLE";
            break;
         case MULTIBOOT_MEMORY_NVS:
            type_str = "MULTIBOOT_MEMORY_NVS";
            break;
      }

      debug("[0x%llx - 0x%llx] %s\n", entry->addr, entry->addr + entry->len - 1, type_str);
      entry++;
   }

   // 0x0 zone libre donc on peut écrire
   int *ptr_in_available_mem;
   ptr_in_available_mem = (int*)0x0;
   debug("Available mem (0x0): before: 0x%x ", *ptr_in_available_mem); // read
   *ptr_in_available_mem = 0xaaaaaaaa;                           // write
   debug("after: 0x%x\n", *ptr_in_available_mem);                // check

   // 0xf0000 zone réservée mais pas encore de pagination donc valeur non modifée sans page fault
   int *ptr_in_reserved_mem;
   ptr_in_reserved_mem = (int*)0xf0000;
   debug("Reserved mem (at: 0xf0000):  before: 0x%x ", *ptr_in_reserved_mem); // read
   *ptr_in_reserved_mem = 0xaaaaaaaa;                           // write
   debug("after: 0x%x\n", *ptr_in_reserved_mem);                // check

   // 0xf0000 zone réservée mais pas encore de pagination donc valeur non modifée sans page fault
   int *ptr;
   ptr = (int*)0x8000010;
   debug("Outside mem (at: 0x8000010):  before: 0x%x ", *ptr); // read
   *ptr = 0xaaaaaaaa;                           // write
   debug("after: 0x%x\n", *ptr);                // check

   /*
      1 Mo = 0x100000
      128 Mo = 0x8000000
      Plage : 0x0 - 0x7FFFFFF
   */
}
