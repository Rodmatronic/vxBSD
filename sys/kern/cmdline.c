/*
 * configure parametres from cmdline to
 * kernel vars struct.
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/var.h>

char params[128][2][128];
int nparams = 0;

void set_kcfg(void){
    for (int i = 0; i < nparams; i++){
        if (params[i][1][0] == 0)
            continue;
        if (strncmp(params[i][0], "active_tty", sizeof(params[0])) == 0){
            vars.active_tty = strtoull(params[i][1], NULL, 10);
        } else if (strncmp(params[i][0], "ctrlaltdel", sizeof(params[0])) == 0){
            if (strtoull(params[i][1], NULL, 10))
                vars.ctrlaltdel = true;
            else
                vars.ctrlaltdel = false;
        } else if (strncmp(params[i][0], "debug_port", sizeof(params[0])) == 0){
            vars.debug_port = strtoull(params[i][1], NULL, 10);
        } else if (strncmp(params[i][0], "diagnostic", sizeof(params[0])) == 0){
            if (strtoull(params[i][1], NULL, 10))
                vars.diagnostic = true;
            else
                vars.diagnostic = false;
        } else if (strncmp(params[i][0], "domainname", sizeof(params[0])) == 0){
            strncpy(vars.domainname, params[i][1], sizeof(params[0][0]));
        } else if (strncmp(params[i][0], "init", sizeof(params[0])) == 0){
            safestrcpy(vars.init, params[i][1], sizeof(params[0][0]));
        } else if (strncmp(params[i][0], "nodename", sizeof(params[0])) == 0){
            safestrcpy(vars.nodename, params[i][1], sizeof(params[0][0]));
        } else if (strncmp(params[i][0], "printf_bg", sizeof(params[0])) == 0){
            vars.printf_bg = (uint32_t)strtoull(params[i][1], NULL, 16);
        } else if (strncmp(params[i][0], "printf_fg", sizeof(params[0])) == 0){
            vars.printf_fg = (uint32_t)strtoull(params[i][1], NULL, 16);
        } else if (strncmp(params[i][0], "root", sizeof(params[0])) == 0){
            if ((vars.rootdev = MKNAME(params[i][1])) < 0)
                vars.rootdev = -1;
        } else if (strncmp(params[i][0], "console", sizeof(params[0])) == 0){
            strncpy(vars.console, params[i][1], sizeof(params[0][0]));
        }
    }
}

// build kernel config from cmdline
int cmdline_apply(void){
    char cmdline[1024];
    safestrcpy(cmdline, vars.cmdline, CONFIG_STRING_LEN);
    char *separated = strtok(cmdline, " ");

    for (int i = 0; separated != NULL && i < sizeof(params[0][0]); i++){
        safestrcpy(params[i][0], separated, sizeof(params[0][0]));
        separated = strtok(NULL, " ");
        nparams = i+1;
    }
    for (int i = 0; i < nparams; i++){
        char *paramval;
        safestrcpy(params[i][1], params[i][0], sizeof(params[0][0]));
        strtok(params[i][0], "=");
        paramval = strtok(NULL, "=");
        if (paramval == NULL){
            params[i][1][0] = 0;
            continue;
        }
        safestrcpy(params[i][1], paramval, sizeof(params[0][0]));
    }
    set_kcfg();
    return 0;
}
