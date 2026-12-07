/*
 * OPL Ultimate - bootstrap ELF
 *
 * Este arquivo comprova o fluxo básico de compilação para PS2.
 * NÃO é o Open PS2 Loader e ainda não carrega jogos, DVD, USB, SMB ou IGR.
 * A integração real deve ser feita sobre o código-fonte de uma versão do OPL.
 */

#include <tamtypes.h>
#include <kernel.h>
#include <debug.h>

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    init_scr();
    scr_setXY(0, 0);
    scr_clear();

    scr_printf("OPL ULTIMATE\n");
    scr_printf("------------------------------\n");
    scr_printf("Build de teste para PlayStation 2\n\n");
    scr_printf("Este ELF e apenas um prototipo.\n");
    scr_printf("Ainda nao e o carregador OPL.\n\n");
    scr_printf("Proxima etapa:\n");
    scr_printf("- Integrar o codigo-fonte oficial do OPL\n");
    scr_printf("- Criar a interface PS5 Dark\n");
    scr_printf("- Preservar USB / SMB / HDD / DVD / IGR\n");

    while (1) {
        SleepThread();
    }

    return 0;
}
