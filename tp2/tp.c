/* GPLv2 (c) Airbus */
#include <debug.h>
#include <intr.h>

void __attribute__((naked)) bp_handler() {
	/*
	ebp + 4 ou 4(%ebp) pointe vers eip
	c'est l'adresse de l'instruction qui suit immédiatement
	le déclenchement dans bp_trigger (donc un ret)
	*/
	asm volatile (
		"pusha\t\n"
		"popa\t\n"
		"iret\t\n"
	);
}

void bp_trigger() {
	__asm__ volatile("int $3");
	debug("BP TRIGGER\t\n");
}

void tp() {
	idt_reg_t idtr;
	get_idtr(idtr);

	debug("Adresse IDTR : 0x%p\n", idtr.desc);

   	bp_trigger();

	/*
	00303f72 <bp_handler>:
	303f72:	55                   	push   %ebp
	303f73:	89 e5                	mov    %esp,%ebp
	303f75:	83 ec 08             	sub    $0x8,%esp
	303f78:	83 ec 0c             	sub    $0xc,%esp
	303f7b:	68 8a 48 30 00       	push   $0x30488a
	303f80:	e8 4b f1 ff ff       	call   3030d0 <printf>
	303f85:	83 c4 10             	add    $0x10,%esp
	303f88:	90                   	nop
	303f89:	c9                   	leave
	303f8a:	c3                   	ret

	00303f8b <bp_trigger>:
	303f8b:	55                   	push   %ebp
	303f8c:	89 e5                	mov    %esp,%ebp
	303f8e:	cc                   	int3

	La dernière instruction est ret qui ne dépile que EIP
	et saute à cette adresse. Ce n'est pas cohérent car
	lors de int $3, le processeur bascule en mode interruption
	et pousse sur la pile EFLAGS, CS, EIP. iret restaure tous ces registres.
	*/
}
