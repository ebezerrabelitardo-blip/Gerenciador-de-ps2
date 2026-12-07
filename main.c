// Gerenciador de arquivos simples para PS2 (ps2sdk)
// Dispositivos: mass: (USB), mc0:/mc1: (memory card)
#include <kernel.h>
#include <sifrpc.h>
#include <iopcontrol.h>
#include <loadfile.h>
#include <sbv_patches.h>
#include <debug.h>
#include <libpad.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

extern unsigned char usbd_irx[];
extern unsigned int size_usbd_irx;
extern unsigned char usbhdfsd_irx[];
extern unsigned int size_usbhdfsd_irx;

#define MAXE 512
#define ROWS 20

typedef struct {
    char name[256];
    int isdir;
    unsigned long size;
} Entry;

static char padBuf[256] __attribute__((aligned(64)));
static Entry ents[MAXE];
static int nents = 0;
static char cwd[512] = "";   // vazio = lista de dispositivos
static char clip[512] = "";
static char msg[128] = "";
static char copybuf[65536];

static void delay(int n)
{
    volatile int i;
    for (i = 0; i < n; i++)
        ;
}

static void join(char *out, size_t sz, const char *dir, const char *name)
{
    size_t l = strlen(dir);
    snprintf(out, sz, "%s%s%s", dir, (l && dir[l - 1] == '/') ? "" : "/", name);
}

static int cmp(const void *a, const void *b)
{
    const Entry *x = (const Entry *)a;
    const Entry *y = (const Entry *)b;
    if (x->isdir != y->isdir)
        return y->isdir - x->isdir;
    return strcasecmp(x->name, y->name);
}

static void list(void)
{
    nents = 0;
    if (!cwd[0]) {
        const char *devs[] = {"mass:", "mc0:", "mc1:"};
        int i;
        for (i = 0; i < 3; i++) {
            strcpy(ents[i].name, devs[i]);
            ents[i].isdir = 1;
            ents[i].size = 0;
        }
        nents = 3;
        return;
    }
    DIR *d = opendir(cwd);
    if (!d) {
        snprintf(msg, sizeof msg, "Erro ao abrir %s", cwd);
        cwd[0] = 0;
        list();
        return;
    }
    struct dirent *de;
    while ((de = readdir(d)) != NULL && nents < MAXE) {
        char path[800];
        struct stat st;
        Entry *e = &ents[nents];
        if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
            continue;
        join(path, sizeof path, cwd, de->d_name);
        memset(&st, 0, sizeof st);
        strncpy(e->name, de->d_name, 255);
        e->name[255] = 0;
        e->isdir = (stat(path, &st) == 0) ? (S_ISDIR(st.st_mode) ? 1 : 0) : 0;
        e->size = (unsigned long)st.st_size;
        nents++;
    }
    closedir(d);
    qsort(ents, nents, sizeof(Entry), cmp);
}

static int copyfile(const char *src, const char *dst)
{
    size_t n;
    int r = 0;
    FILE *a = fopen(src, "rb");
    if (!a)
        return -1;
    FILE *b = fopen(dst, "wb");
    if (!b) {
        fclose(a);
        return -1;
    }
    while ((n = fread(copybuf, 1, sizeof copybuf, a)) > 0) {
        if (fwrite(copybuf, 1, n, b) != n) {
            r = -1;
            break;
        }
    }
    fclose(a);
    fclose(b);
    return r;
}

static void go_up(void)
{
    size_t len = strlen(cwd);
    char *p;
    if (len && cwd[len - 1] == '/')
        cwd[len - 1] = 0;
    p = strrchr(cwd, '/');
    if (p)
        p[1] = 0;
    else
        cwd[0] = 0;
}

static void line(const char *s)
{
    scr_printf("%-79.79s\n", s);
}

static void draw(int sel, int top)
{
    char b[300];
    int i;
    scr_setXY(0, 0);
    line("GERENCIADOR DE ARQUIVOS PS2");
    snprintf(b, sizeof b, "Local: %s", cwd[0] ? cwd : "(dispositivos)");
    line(b);
    for (i = 0; i < ROWS; i++) {
        int k = top + i;
        if (k < nents) {
            Entry *e = &ents[k];
            if (e->isdir)
                snprintf(b, sizeof b, "%c [%.60s]", k == sel ? '>' : ' ', e->name);
            else
                snprintf(b, sizeof b, "%c %-48.48s %10lu", k == sel ? '>' : ' ', e->name, e->size);
        } else {
            b[0] = 0;
        }
        line(b);
    }
    line("");
    line(msg);
    line("X=abrir O=voltar []=copiar L1=colar TRI=apagar SELECT=atualizar");
}

static void init_pad(void)
{
    int s;
    padInit(0);
    padPortOpen(0, 0, padBuf);
    do {
        s = padGetState(0, 0);
    } while (s != PAD_STATE_STABLE && s != PAD_STATE_FINDCTP1);
}

int main(void)
{
    int ret, i;
    int sel = 0, top = 0, pend = -1, rep = 0, dirty = 1;
    unsigned int old = 0;
    struct padButtonStatus pb;

    SifInitRpc(0);
    while (!SifIopReset("", 0)) {
    }
    while (!SifIopSync()) {
    }
    SifInitRpc(0);
    sbv_patch_enable_lmb();
    sbv_patch_disable_prefix_check();

    init_scr();
    scr_printf("Carregando modulos...\n");
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:PADMAN", 0, NULL);
    SifLoadModule("rom0:MCMAN", 0, NULL);
    SifLoadModule("rom0:MCSERV", 0, NULL);
    SifExecModuleBuffer(usbd_irx, size_usbd_irx, 0, NULL, &ret);
    SifExecModuleBuffer(usbhdfsd_irx, size_usbhdfsd_irx, 0, NULL, &ret);

    scr_printf("Aguardando USB...\n");
    for (i = 0; i < 4; i++)
        delay(50000000);

    init_pad();
    list();

    while (1) {
        int st = padGetState(0, 0);
        if ((st == PAD_STATE_STABLE || st == PAD_STATE_FINDCTP1) && padRead(0, 0, &pb)) {
            unsigned int pad = 0xffff ^ pb.btns;
            unsigned int nw = pad & ~old;
            old = pad;

            if (pad & (PAD_UP | PAD_DOWN)) {
                rep++;
                if (rep > 12 && (rep % 3) == 0)
                    nw |= pad & (PAD_UP | PAD_DOWN);
            } else {
                rep = 0;
            }

            if (nw) {
                dirty = 1;
                msg[0] = 0;
                if (!(nw & PAD_TRIANGLE))
                    pend = -1;

                if ((nw & PAD_UP) && sel > 0)
                    sel--;
                if ((nw & PAD_DOWN) && sel < nents - 1)
                    sel++;

                if ((nw & PAD_CROSS) && nents) {
                    Entry *e = &ents[sel];
                    if (e->isdir) {
                        if (!cwd[0]) {
                            snprintf(cwd, sizeof cwd, "%s/", e->name);
                        } else {
                            char p[800];
                            join(p, sizeof p, cwd, e->name);
                            snprintf(cwd, sizeof cwd, "%s/", p);
                        }
                        sel = top = 0;
                        list();
                    } else {
                        snprintf(msg, sizeof msg, "Arquivo: %.60s (%lu bytes)", e->name, e->size);
                    }
                }

                if ((nw & PAD_CIRCLE) && cwd[0]) {
                    go_up();
                    sel = top = 0;
                    list();
                }

                if ((nw & PAD_SQUARE) && nents && cwd[0] && !ents[sel].isdir) {
                    join(clip, sizeof clip, cwd, ents[sel].name);
                    snprintf(msg, sizeof msg, "Copiado: %.80s", ents[sel].name);
                }

                if ((nw & PAD_L1) && clip[0] && cwd[0]) {
                    const char *base = strrchr(clip, '/');
                    char dst[800];
                    struct stat s2;
                    base = base ? base + 1 : clip;
                    join(dst, sizeof dst, cwd, base);
                    if (stat(dst, &s2) == 0) {
                        snprintf(msg, sizeof msg, "Ja existe: %.80s", base);
                    } else if (copyfile(clip, dst) == 0) {
                        snprintf(msg, sizeof msg, "Colado: %.80s", base);
                        list();
                    } else {
                        snprintf(msg, sizeof msg, "Erro ao copiar: %.80s", base);
                    }
                }

                if ((nw & PAD_TRIANGLE) && cwd[0] && nents) {
                    if (pend == sel) {
                        char p[800];
                        int r;
                        join(p, sizeof p, cwd, ents[sel].name);
                        r = ents[sel].isdir ? rmdir(p) : remove(p);
                        snprintf(msg, sizeof msg, r == 0 ? "Apagado." : "Erro ao apagar (pasta cheia?).");
                        pend = -1;
                        list();
                    } else {
                        pend = sel;
                        snprintf(msg, sizeof msg, "Aperte TRI de novo para apagar: %.60s", ents[sel].name);
                    }
                }

                if (nw & PAD_SELECT)
                    list();

                if (sel >= nents)
                    sel = nents ? nents - 1 : 0;
                if (sel < top)
                    top = sel;
                if (sel >= top + ROWS)
                    top = sel - ROWS + 1;
            }
        }
        if (dirty) {
            draw(sel, top);
            dirty = 0;
        }
        delay(800000);
    }
    return 0;
}
