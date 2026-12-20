/* GPLv2 (c) Airbus */
#include <cr.h>
#include <pagemem.h>
#include <debug.h>

void print_cr3() {
	uint32_t cr3_val;
	cr3_val = (uint32_t)get_cr3();
	printf("CR3 : %x\n", cr3_val);

	// L'adresse du PG est sur 32 bits mais seuls les 20 bits de poids forts sont stockés (les autres sont à 0)
	cr3_reg_t cr3;
	*(uint32_t *)&cr3 = cr3_val;
	printf("CR3 PDE addr : %x\n", cr3.addr << 12);
}

void tp() {
	// Q1
	print_cr3();

	// Q2 (Allocation d'un nouveau PGD)
	pde32_t *pgd = (pde32_t *)0x600000;
	set_cr3((uint32_t)pgd);
	print_cr3();

	printf("\n");

	// Q4, Q5 et Q6 (besoin d'une deuxième page de table pour mapper le pgd et les ptb)
	/*
		En-têtes de programme :
	Type           Décalage Adr. vir.  Adr.phys.  T.Fich. T.Mém.  Fan Alignement
	LOAD           0x000094 0x00300000 0x00300000 0x0000c 0x0000c RWE 0x4
	LOAD           0x000000 0x00300010 0x00300010 0x00000 0x02000 RW  0x10
	LOAD           0x0000b0 0x00302010 0x00302010 0x02920 0x03550 RWE 0x20

	=>

	Segment 1 : 0x00300000 à 0x0030000c
	Segment 2 : 0x00300010 à 0x00302010
	Segment 3 : 0x00302010 à 0x00305560

	Conclusion : il faut identity mapper on va dire les 8 premiers Mo.
		- Les 4 premiers pour continuer à exécuter le noyau
		- Les 4 suivants pour que le code C puisse continuer à lire et modifier le PGD et les tables de pagination.
	*/
	pte32_t *ptb0 = (pte32_t *)0x601000;
	pte32_t *ptb1 = (pte32_t *)0x602000;

	memset(pgd, 0, 1024 * sizeof(pde32_t));
	memset(ptb0, 0, 1024 * sizeof(pte32_t));
	memset(ptb1, 0, 1024 * sizeof(pte32_t));

	for (int i = 0; i < 1024; i++) {
		ptb0[i].p = 1;
		ptb0[i].rw = 1;
		ptb0[i].lvl = 0;
		ptb0[i].addr = i;

		ptb1[i].p = 1;
		ptb1[i].rw = 1;
		ptb1[i].lvl = 0;
		ptb1[i].addr = i + 1024;
	}

	pgd[0].p = 1;
	pgd[0].rw = 1;
	pgd[0].lvl = 0;
	pgd[0].addr = (uint32_t)ptb0 >> 12;

	pgd[1].p = 1;
	pgd[1].rw = 1;
	pgd[1].lvl = 0;
	pgd[1].addr = (uint32_t)ptb1 >> 12;

	// Page Fault si 0x600000-0x602000 n'est pas mappé

	for (int i = 0; i < 2; i++) {
		printf("PGD %d : %x\n", i, pgd[i].addr << 12);
	}

	printf("Q6 PTB0[%d] : %x\n", 0, ptb0[0].addr << 12);
	printf("Q6 PTB0[%d] : %x\n", 1023, ptb0[1023].addr << 12);
	printf("Q6 PTB1[%d] : %x\n", 0, ptb1[0].addr << 12);
	printf("Q6 PTB1[%d] : %x\n", 1023, ptb1[1023].addr << 12);

	// Q7

	/* 
	0xc0000000
	<=> 1100 0000 0000 0000 0000 0000 0000 0000
	*/

	pde32_t *pgd_virt = (pde32_t *)0xC0000000;
	uint32_t pgd_idx = (uint32_t)pgd_virt >> 22; // 10 bits
	uint32_t ptb_idx = ((uint32_t)pgd_virt >> 12) & 0x3FF; // 10 bits

	// Création d'une nouvelle PTB3
	pte32_t *ptb3 = (pte32_t *)0x603000;
	memset(ptb3, 0, 1024 * sizeof(pte32_t));
	ptb3[ptb_idx].p = 1;
	ptb3[ptb_idx].rw = 1;
	ptb3[ptb_idx].lvl = 0;
	ptb3[ptb_idx].addr = (uint32_t)pgd >> 12;

	// Création d'une nouvelle entrée dans le PGD (liée à PTB3)
	pgd[pgd_idx].p = 1;
	pgd[pgd_idx].rw = 1;
	pgd[pgd_idx].lvl = 0;
	pgd[pgd_idx].addr = (uint32_t)ptb3 >> 12;

	// Q8
	/*
	0x700000 et 0x7ff000 sont toutes deux entre 4 Mo et 8 Mo donc déjà dans la table pgd[1] qui pointe verse ptb[1].
	*/
	ptb1[(0x700000 >> 12) & 0x3FF].addr = 0x2000 >> 12;
	ptb1[(0x7FF000 >> 12) & 0x3FF].addr = 0x2000 >> 12;

	// Q9
	// *(uint32_t *)&pgd[0] = 0; // Fait crasher

	//Q3 (Activation de la pagination), a faire a la fin
	uint32_t cr0_val = (uint32_t)get_cr0();
	cr0_reg_t *cr0 = (cr0_reg_t *)&cr0_val;
	cr0->pg = 1;
	set_cr0(cr0_val);

	printf("Q7 via pgd_virt[0] : %x\n", pgd_virt[0].addr << 12);
	printf("Q7 PGD %d : %x\n", pgd_idx, pgd[pgd_idx].addr << 12);
	printf("Q7 PTB3[%d] : %x\n", ptb_idx, ptb3[ptb_idx].addr << 12);

	printf("A l'adresse %x : %s\n", 0x700000, (char*)0x700000);
	printf("A l'adresse %x : %s\n", 0x7FF000, (char*)0x7FF000);
}
