#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/proc.h>
#include <kernel/ioctls.h>
#include <kernel/errno.h>
#include <kernel/tty.h>
#include <kernel/x86.h>
#include <driver/screen.h>
#include <kernel/file.h>
#include <kernel/major.h>

int do_munmap(uint32_t addr, uint32_t size){
    addr = PGROUNDUP(addr);
    size = PGROUNDUP(size);

    if (deallocuvm(myproc()->pgdir, addr + size, addr) == 0)
        return -ENOMEM;

    return 0;
}

int do_mmap(struct file * file, uint32_t addr, uint32_t length, uint32_t prot, uint32_t flags, uint32_t pgoffset){
    struct proc *p = myproc();
    unsigned long i, start, oldsz;
    static char zeros[4096];

    debug("file 0x%x, addr 0x%x, length 0x%x, prot 0x%x, flags 0x%x,  pgoffset 0x%x\n", file, addr, length, prot, flags, pgoffset);

    if (file != 0 && !(flags & MAP_ANONYMOUS)){
        ilock(file->ip);

        // fbdev requires special memory access
        if (MAJOR(file->ip->dev) == DISPLAY_MAJOR){
            p->sz = PGROUNDUP(p->sz);
            uint32_t framebuffer = real_framebuffer_address;
            uint32_t vstart = p->sz;
            if (mappages(p->pgdir, (void*)p->sz, length, framebuffer, PTE_W | PTE_U | PTE_D)){
                iunlock(file->ip);
                return -ENOMEM;
            }

            p->sz = p->sz + length;
            switchuvm(p);
            iunlock(file->ip);
            return vstart;
        } else {
            iunlock(file->ip);
            return -EINVAL;
        }
    }

    p->sz = PGROUNDUP(p->sz);
    start = PGROUNDUP(p->sz);
    length = PGROUNDUP(length);

    if (addr == 0){
        oldsz = start;
        if (grow_proc(length) < 0)
            return -ENOMEM;
        for(i = 0; i < length; i += 4096)
            copyout(p->pgdir, oldsz + i, zeros, 4096);

        debug("extending proc size\n");
        switchuvm(p);
        return oldsz;
    }

    debug("memory mapping addresses\n");

    if (flags & MAP_FIXED){
        if (addr % 4096 != 0)
            return -EINVAL;
        deallocuvm(p->pgdir, addr + length, addr);
        if (allocuvm(p->pgdir, addr, addr + length) == 0)
            return -ENOMEM;
        if (addr + length > p->sz)
            p->sz = addr + length;
        for(i = 0; i < length; i += 4096)
            copyout(p->pgdir, addr + i, zeros, 4096);
        switchuvm(p);
        return addr;
    }
    return -ENOMEM;
}
