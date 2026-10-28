#include <kernel/kernel.h>
#include <kernel/types.h>
#include <kernel/syscall.h>
#include <kernel/proc.h>
#include <config/config.h>
#include <kernel/fcntl.h>

/*
 * first user process
 */
void swapper(void){
        extern int sys_chmod(char * path, mode_t mode);
        extern int sys_chown(const char *path, uid_t owner, gid_t group);
        extern int sys_setsid(void);
        extern int sys_open(char * path, mode_t omode, mode_t mode);
        extern int sys_dup(int fd);
        char * argv[] = {"init", 0};
        char * envp[] = {"HOME=/root", "PATH=/usr/bin:/bin:/usr/sbin:/sbin:/usr/pkg/bin:/usr/pkg/sbin:/usr/local/bin:/usr/local/sbin", 0};
        int ret;

        release(&ptable.lock); // Still holding ptable.lock from scheduler.

        if (!vfs_mount_root())
                panic("cannot mount root device %s", DEVTONAME(config.rootdev));

        // paranoia
        sys_chmod("/", 0755);
        sys_chown("/", 0, 0);

        sys_setsid(); // needed for shells to be ran as init, otherwise sysvinit handles this
        if ((ret = sys_open("/dev/ttyE1", O_RDWR, 0)) < 0) // ^
                printf("swapper: could not open /dev/ttyE1: error %d\n", ret);
        else {
                sys_dup(0); // also only needed by shells
                sys_dup(0); // .
        }

        if ((ret = execve(config.init, argv, envp)))
                panic("init '%s' not found: error %d", config.init, ret);
}
