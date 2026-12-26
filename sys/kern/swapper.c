#include <kernel/kernel.h>
#include <kernel/types.h>
#include <kernel/syscall.h>
#include <kernel/proc.h>
#include <kernel/var.h>
#include <kernel/fcntl.h>

/*
 * first user process. responsible
 * for mounting root, making standard
 * I/O and executing init. swapper is
 * special because it exists in the
 * kernel and can execute kernel calls
 * while still being in user-space.
 */
void swapper(void){
        extern int sys_chmod(char * path, mode_t mode);
        extern int sys_chown(const char *path, uid_t owner, gid_t group);
        extern int sys_setsid(void);
        extern int sys_open(char * path, mode_t omode, mode_t mode);
        extern int sys_dup(int fd);
        char console_env[CONFIG_STRING_LEN] = "CONSOLE=";
        strncat(console_env, vars.console, CONFIG_STRING_LEN);

        char * argv[] = {"init", 0};
        char * envp[] = {"HOME=/root", "PATH=/usr/bin:/bin:/usr/sbin:/sbin:/usr/pkg/bin:/usr/pkg/sbin:/usr/local/bin:/usr/local/sbin", "CONSOLE=/dev/ttyE1", 0};
        int ret;

        release(&ptable.lock); // Still holding ptable.lock from scheduler.

        if (!vfs_mount_root())
                panic("cannot mount root device %s", DEVTONAME(vars.rootdev));

        // paranoia
        sys_chmod("/", 0755);
        sys_chown("/", 0, 0);

        sys_setsid(); // needed for shells to be ran as init, otherwise sysvinit handles this
        if ((ret = sys_open(vars.console, O_RDWR, 0)) < 0) // ^
                printf("swapper: could not open %s: error %d\n", vars.console, ret);
        else {
                sys_dup(0); // also only needed by shells
                sys_dup(0); // .
        }

        if ((ret = execve(vars.init, argv, envp)))
                panic("init '%s' not found: error %d", vars.init, ret);
}
