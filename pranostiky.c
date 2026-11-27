/* LLM maintained.
 * Generátor pranostik pro 21. století. CPU-only, offline, žádné deprecated API.
 * Použití: ./pranostiky [-n N] [-s SEED]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

static const char *pred[] = {
    "Padne-li první sníh v Praze v devatenáct hodin",
    "Když svatý Martin přijede na bílém koni o patnáct dní později",
    "Drží-li síť večer o jedenáct milliherzů nad padesát",
    "Klesne-li tlak nad Vinohrady pod tisíc hektopascalů",
    "Ubývá-li měsíc z devadesáti procent nad Žižkovem",
    "Stoupne-li v radiátoru počet jednotek dřív než v kotli",
    "Napadne-li sníh dřív, než se stihne aktualizovat firmware",
    "Rozsvítí-li se lampa dřív než displej s předpovědí",
    "Přijde-li zima s patnáctidenním zpožděním za svatým Martinem",
    "Zamrzne-li voda v hadici dřív než v konvici"
};

static const char *pokrac[] = {
    "do rána bude na účtu o poplatek za čistý vzduch méně.",
    "server odpoví padesát dva a topení se zasekne v režimu zima.",
    "algoritmus vyhlásí jaro a pošle ti o tom tři oznámení.",
    "banka nabídne předplatné na teplou bundu s automatickým obnovením.",
    "soused říká: to není počasí, to je jen aktualizace modelu.",
    "drkota dokončí jednu souvislou čáru a pero zvedne až v dubnu.",
    "výstraha v telefonu dorazí až po roztátí první vločky.",
    "tiskárna ohlásí nízkou hladinu toneru dřív než první sníh.",
    "síť zůstane zamčená a radiátor začne vyprávět o roku devatenáct set osmnáct.",
    "kamera zaznamená bílou barvu a označí ji jako chybu snímání."
};

static uint64_t stav = 0x9e3779b97f4a7c15ULL;

static uint64_t dalsi(void) {
    uint64_t x = stav;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    stav = x;
    return x * 2685821657736338717ULL;
}

static int nahoda(int horni) {
    return (int)(dalsi() % (uint64_t)horni);
}

int main(int argc, char **argv) {
    int pocet = 8;
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            pocet = atoi(argv[++i]);
            if (pocet < 1) pocet = 1;
            if (pocet > 1000) pocet = 1000;
        } else if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) {
            stav = strtoull(argv[++i], NULL, 10);
            if (stav == 0) stav = 0x9e3779b97f4a7c15ULL;
        } else {
            fprintf(stderr, "použití: %s [-n N] [-s SEED]\n", argv[0]);
            return 2;
        }
    }

    for (i = 0; i < pocet; i++) {
        printf("%s, %s\n", pred[nahoda((int)(sizeof(pred)/sizeof(pred[0])))],
                          pokrac[nahoda((int)(sizeof(pokrac)/sizeof(pokrac[0])))]);
    }
    return 0;
}
