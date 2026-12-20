/* GPLv2 (c) Airbus */
#include <debug.h>
#include <segmem.h>
#include <string.h>

void userland() {
   asm volatile ("mov %eax, %cr0");
}

void print_gdt_content(gdt_reg_t gdtr_ptr) {
    seg_desc_t* gdt_ptr;
    gdt_ptr = (seg_desc_t*)(gdtr_ptr.addr);
    int i=0;
    while ((uint32_t)gdt_ptr < ((gdtr_ptr.addr) + gdtr_ptr.limit)) {
        uint32_t start = gdt_ptr->base_3<<24 | gdt_ptr->base_2<<16 | gdt_ptr->base_1;
        uint32_t end;
        if (gdt_ptr->g) {
            end = start + ( (gdt_ptr->limit_2<<16 | gdt_ptr->limit_1) <<12) + 4095;
        } else {
            end = start + (gdt_ptr->limit_2<<16 | gdt_ptr->limit_1);
        }
        debug("%d ", i);
        debug("[0x%x ", start);
        debug("- 0x%x] ", end);
        debug("seg_t: 0x%x ", gdt_ptr->type);
        debug("desc_t: %d ", gdt_ptr->s);
        debug("priv: %d ", gdt_ptr->dpl);
        debug("present: %d ", gdt_ptr->p);
        debug("avl: %d ", gdt_ptr->avl);
        debug("longmode: %d ", gdt_ptr->l);
        debug("default: %d ", gdt_ptr->d);
        debug("gran: %d ", gdt_ptr->g);
        debug("\n");
        gdt_ptr++;
        i++;
    }
}


void tp() {
    gdt_reg_t gdtr_ptr;
    get_gdtr(gdtr_ptr); //__asm__ volatile("sgdt %0" : "=m" (gdtr_ptr));
    print_gdt_content(gdtr_ptr);

    /* ----------- */

    /*
    Un descripteur fait 8 octets
    index = selecteur / 8 = sel >> 3

    15                                    3   2   1  0
    +-------------------------------------+---+------+
    |           Index (13 bits)           |TI | RPL  |
    +-------------------------------------+---+------+
    */
    uint16_t cs_val = get_cs();
    uint16_t ds_val = get_ds();
    uint16_t ss_val = get_ss();
    uint16_t es_val = get_es();
    uint16_t fs_val = get_fs();
    uint16_t gs_val = get_gs();

    debug("CS : 0x%04x -> Index GDT : %d (RPL: %d)\n", cs_val, cs_val >> 3, cs_val & 0x3);
    debug("DS : 0x%04x -> Index GDT : %d (RPL: %d)\n", ds_val, ds_val >> 3, ds_val & 0x3);
    debug("SS : 0x%04x -> Index GDT : %d (RPL: %d)\n", ss_val, ss_val >> 3, ss_val & 0x3);
    debug("ES : 0x%04x -> Index GDT : %d (RPL: %d)\n", es_val, es_val >> 3, es_val & 0x3);
    debug("FS : 0x%04x -> Index GDT : %d (RPL: %d)\n", fs_val, fs_val >> 3, fs_val & 0x3);
    debug("GS : 0x%04x -> Index GDT : %d (RPL: %d)\n", gs_val, gs_val >> 3, gs_val & 0x3);

    /* 
    On constate qu'à part cs qui a l'index 1, ils sont tous à l'index 2 dans la GDT.
    C'est la configuration minimale de la GDT pour le modèle flat complet. Un descripteur avec droits RX pour exécuter des instructions,
    et un descripteur avec des droits RW pour pouvoir lire et écrire.
    Si on gère deux niveaux de privilèges (Ring 0 et Ring 3), on double ces descripteurs.
    */

    /* ----------- */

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
            .dpl = 3,     // DPL à 3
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
            .dpl = 3,     // DPL à 3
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

    // Mise à jour des segments
    // Index 2, TI = 0, RPL = 0 -> Index (2 << 3) | TI (0) | RPL (0) = 0x10 (car 2 << 3 = 2 * 8 = 16 = 0x10)
    set_ds(0x10);
    set_ss(0x10);
    set_es(0x10);
    set_fs(0x10);
    set_gs(0x10);
    // Index 1, TI = 0, RPL = 0 -> 1 << 3 = 0x08
    set_cs(0x08);

    print_gdt_content(new_gdtr);

    /* ----------- */

    char src[64];
    char *dst = 0;

    memset(src, 0xff, 64);

    // Nouveau sélecteur de segment indice 3 = (3 << 3) | 0 = 24 = 0x18
    set_es(0x18);

    /* 
    Q10 : Il n'y a pas de faute mémoire car le noyau n'a pas configuré les tables
    de page en marquant la première page comme non mappée / interdite.
    La pagination n'est pas activée.
    */
    _memcpy8(dst, src, 32);

    // Q11 :  Crash car la limite dépasse les 32 octets du segment
    // _memcpy8(dst, src, 64);

    /* ----------- */

    // Index=5, TI=0, RPL=3 -> (5 << 3) | 3 = 0x2B
    set_ds(0x2B);
    set_es(0x2B);
    set_fs(0x2B);
    set_gs(0x2B);
    set_ss(0x2B);

    /*
    Pas d'erreur lors du chargement de DS, ES, FS, GS car le CPU vérifie max(CPL, RPL) <= DPL.
    Or ici, CPL=0 et RPL=3 donc max(0,3) <= 3, OK.
    Lors du chargement de SS, le CPU déclenche une #GP car il pour le segment de pile le CPU vérifie RPL=CPL et DPL=CPL.
    Les deux conditions échouent.
    */

    fptr32_t target;
    target.offset = (offset_t)userland;
    target.segment = (4 << 3) | 3; // Index Q12 (4) avec RPL = 3

    /*
    Le farjump échoue aussi car pour un saut vers un segment non-conforme, le noyau vérifie CPL = DPL et RPL <= CPL
    */

    farjump(target);
}
