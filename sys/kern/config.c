/*-
 * Copyright (c) 1994 William F. Jolitz, TeleMuse
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *	This software is a component of "386BSD" developed by
 *	William F. Jolitz, TeleMuse.
 * 4. Neither the name of the developer nor the name "386BSD"
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 * 5. Non-commercial distribution of this complete file in either source and/or
 *    binary form at no charge to the user (such as from an official Internet
 *    archive site) is permitted.
 * 6. Commercial distribution and sale of this complete file in either source
 *    and/or binary form on any media, including that of floppies, tape, or
 *    CD-ROM, or through a per-charge download such as that of a BBS, is not
 *    permitted without specific prior written permission.
 * 7. Non-commercial and/or commercial distribution of an incomplete, altered,
 *    or otherwise modified file in either source and/or binary form is not
 *    permitted.
 *
 * THIS SOFTWARE IS A COMPONENT OF 386BSD DEVELOPED BY WILLIAM F. JOLITZ
 * AND IS INTENDED FOR RESEARCH AND EDUCATIONAL PURPOSES ONLY. THIS
 * SOFTWARE SHOULD NOT BE CONSIDERED TO BE A COMMERCIAL PRODUCT.
 * THE DEVELOPER URGES THAT USERS WHO REQUIRE A COMMERCIAL PRODUCT
 * NOT MAKE USE OF THIS WORK.
 *
 * THIS SOFTWARE IS PROVIDED BY THE DEVELOPER ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE DEVELOPER BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * $Id: config.c,v 1.1 94/10/20 00:02:46 bill Exp Locker: bill $
 * Software module configuration.
 */

#include <types.h>
#include <defs.h>
#include <param.h>
#include <memlayout.h>
#include <mmu.h>
#include <proc.h>
#include <x86.h>
#include <config.h>
#include <time.h>
#include <version.h>
#include <traps.h>
#include <fs.h>
#include <major.h>
#include <modconfig.h>
#include <isa_driver.h>


/*
 * Module Communications, by class type.
 */

// modules that arent PCI, ISA, et al.
struct module mainboard_modules[] = {
    {cpu_probe, cpu_extra, "cpu"},
    {pci_probe, pci_extra, "pci"},
    {0, 0}
};

struct module isa_modules[] = {
    {attimer_probe, attimer_extra, "attimer"},
    {pic_probe, pic_extra, "pic"},
    {uart_probe, uart_extra, "uart"},
    {kbd_probe, kbd_extra, "kbd"},
    //{floppy_probe, floppy_extra, "fd"},
    {ide_probe, ide_extra, "wd"},
    {0, 0}
};

struct module pci_modules[] = {
    {0, 0}
};

/* tell all modules of a class type to initialize themselves */
void module_scan_init(int TYPE){
    char * parent;
    int i, number = 0;

    switch (TYPE){
        case TYPE_ISA:
            parent = "isa0";
            for (i = 0; isa_modules[i].name != 0; i++){
                number = isa_modules[i].probe();
                if (number > -1){
                    printf("%s%d at %s", isa_modules[i].name, number, parent);
                    if (isa_modules[i].extra != 0)
                        isa_modules[i].extra();
                    printf("\n");
                }
            }
            break;
        case TYPE_PCI:
            parent = "pci0";
            for (i = 0; pci_modules[i].name != 0; i++){
                number = pci_modules[i].probe();
                if (number > -1){
                    printf("%s%d at %s", pci_modules[i].name, number, parent);
                    if (pci_modules[i].extra != 0)
                        pci_modules[i].extra();
                    printf("\n");
                }
            }
            break;
        case TYPE_MAINBOARD:
            parent = "mainboard";
            for (i = 0; mainboard_modules[i].name != 0; i++){
                number = mainboard_modules[i].probe();
                if (number > -1){
                    printf("%s%d at %s", mainboard_modules[i].name, number, parent);
                    if (mainboard_modules[i].extra != 0)
                        mainboard_modules[i].extra();
                    printf("\n");
                }
            }
            break;
        default:
            parent = "unknown";
            break;
    }
}
