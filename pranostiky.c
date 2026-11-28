/* Deterministický generátor pranostik pro 21. století.
 * CPU-only, offline, čistý C99, žádné deprecated API.
 *
 * Model v2: kondice (předpoklad) a apodosa (pokračování) mají téma.
 * Apodosa se smí párovat jen s kondicí stejného tématu, nebo je
 * univerzální. Všechny přípustné páry tvoří balíček, který se před
 * výpisem deterministicky promíchá (Fisher–Yates). Díky tomu se žádný
 * pár neopakuje, dokud se nevyčerpá celý balíček.
 *
 * Pevné kalendářní dny mají vlastní ověřenou pranostiku, která se při
 * použití -d vypíše jako první; zbytek řádků dodá generativní model.
 *
 * Použití: ./pranostiky [-n N] [-s SEED] [-t TEMA] [-d DATE] [-l] [-h] [-v]
 */
#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_POCET 1000

enum tema {
    T_SIT = 0,
    T_KALENDAR,
    T_BYRO,
    T_HARDWARE,
    T_DOMA,
    T_COUNT
};

static const char *const nazvy_temat[] = {
    "sit", "kalendar", "byro", "hardware", "doma"
};

typedef struct {
    const char *text;
    unsigned tema;
} Kondice;

typedef struct {
    const char *text;
    unsigned tema;
    int univerzalni;
} Apodosa;

static const Kondice kondice[] = {
    /* síť, telemetrie, časová autorita */
    { "Drží-li síť večer o jedenáct milliherzů nad padesát", T_SIT },
    { "Zaznamená-li čidlo 50,003 hertzů v okamžiku, kdy padá vločka", T_SIT },
    { "Vypne-li se PTP grandmaster těsně před půlnocí", T_SIT },
    { "Projde-li telemetrie přes tři uzly a žádný nepřizná zpoždění", T_SIT },
    { "Zvedne-li se hladina šumu v radiátoru dřív než v kotli", T_SIT },

    /* kalendář, svátci, lunární cyklus */
    { "Když svatý Martin přijede na bílém koni o patnáct dní později", T_KALENDAR },
    { "Padne-li první sníh v Praze v devatenáct hodin", T_KALENDAR },
    { "Ubývá-li měsíc z devadesáti procent nad Žižkovem", T_KALENDAR },
    { "Přijde-li zima s patnáctidenním zpožděním za svatým Martinem", T_KALENDAR },
    { "Svitne-li slunce na Mikuláše, ale jen do kuchyně", T_KALENDAR },

    /* byrokracie, algoritmy, předplatné */
    { "Odhadne-li algoritmus jaro dřív než teploměr na balkoně", T_BYRO },
    { "Aktualizuje-li se předpověď častěji než počasí samo", T_BYRO },
    { "Nabídne-li banka předplatné s automatickým obnovením", T_BYRO },
    { "Pošle-li systém tři oznámení o jedné vločce", T_BYRO },
    { "Změní-li se cena tepla v katalogu dvakrát za odpoledne", T_BYRO },

    /* hardware, plotr, periferie */
    { "Napadne-li sníh dřív, než se stihne aktualizovat firmware", T_HARDWARE },
    { "Rozsvítí-li se lampa dřív než displej s předpovědí", T_HARDWARE },
    { "Dokončí-li drkota jednu souvislou čáru a zvedne pero", T_HARDWARE },
    { "Ohlásí-li tiskárna nízkou hladinu toneru před první vločkou", T_HARDWARE },
    { "Zamrzne-li voda v hadici dřív než v konvici", T_HARDWARE },

    /* domov, kuchyně, sousedé */
    { "Řekne-li soused, že to není počasí, ale jen model", T_DOMA },
    { "Koupí-li rohlík v devět a sní ho v jedenáct", T_DOMA },
    { "Otevře-li se okno dřív, než se vyvětrá kvas", T_DOMA },
    { "Přestane-li kohoutek kapat v pravé poledne", T_DOMA },
    { "Schovají-li se mraky za komín dřív než za horu", T_DOMA }
};

static const Apodosa apodosa[] = {
    /* síť */
    { "server odpoví padesát dva a topení se zasekne v režimu zima.", T_SIT, 0 },
    { "displej ukáže jednu vteřinu a pak se vrátí k minulému týdnu.", T_SIT, 0 },
    { "beacon odešle zprávu dřív, než ji kdo přečte.", T_SIT, 0 },
    { "chrony se přizná k chybě a okamžitě ji odpustí.", T_SIT, 0 },
    { "síť zůstane zamčená a radiátor začne vyprávět o roce devatenáct set osmnáct.", T_SIT, 0 },

    /* kalendář */
    { "jaro se ohlásí o půlnoci, ale jen v kalendáři.", T_KALENDAR, 0 },
    { "měsíc se otočí k jinému uzlu a nechá na stole jen stín.", T_KALENDAR, 0 },
    { "svatý Martin si odloží koně do garáže a přijede až v květnu.", T_KALENDAR, 0 },
    { "vločka počká na souhlas datované komise.", T_KALENDAR, 0 },
    { "den se zkrátí o minutu, aby se vešel do tabulky.", T_KALENDAR, 0 },

    /* byro */
    { "do rána bude na účtu o poplatek za čistý vzduch méně.", T_BYRO, 0 },
    { "banka nabídne předplatné na teplou bundu s automatickým obnovením.", T_BYRO, 0 },
    { "výstraha dorazí až po roztátí a bude označena jako vyřešená.", T_BYRO, 0 },
    { "cena tepla se zvýší, aby se nezměnila.", T_BYRO, 0 },
    { "formulář se vrátí k podání s poznámkou: doplňte sníh.", T_BYRO, 0 },

    /* hardware */
    { "drkota dokončí jednu souvislou čáru a pero zvedne až v dubnu.", T_HARDWARE, 0 },
    { "firmware se opraví sám, ale jen na jeden den.", T_HARDWARE, 0 },
    { "tiskárna vydá teplou stránku a omluví se za ni.", T_HARDWARE, 0 },
    { "výstup z čidla se zaokrouhlí na včerejšek.", T_HARDWARE, 0 },
    { "konektor zůstane v zemi a bude se tvářit, že je to záměr.", T_HARDWARE, 0 },

    /* domov */
    { "v konvici se usadí prach a bude se jmenovat sníh.", T_DOMA, 0 },
    { "rohlík vychladne dřív, než se stihne vzít do ruky.", T_DOMA, 0 },
    { "kvas si odpočine a pošle pozdrav z roku devatenáct set osmnáct.", T_DOMA, 0 },
    { "kohoutek zakřičí a vrátí se zpět do zdi.", T_DOMA, 0 },
    { "okno se zavře samo, ale jen pro tento rok.", T_DOMA, 0 },

    /* univerzální pokračování, pasuje ke každému tématu */
    { "algoritmus vyhlásí jaro a pošle ti o tom tři oznámení.", T_COUNT, 1 },
    { "soused říká: to není počasí, to je jen aktualizace modelu.", T_COUNT, 1 },
    { "výstraha v telefonu dorazí až po roztátí první vločky.", T_COUNT, 1 },
    { "kamera zaznamená bílou barvu a označí ji jako chybu snímání.", T_COUNT, 1 }
};

/* Pranostiky vázané k pevnému kalendářnímu dni. Pohyblivé svátky
 * (Velikonoce apod.) záměrně nejsou — bez computu by to byla lož. */
typedef struct {
    int mesic;
    int den;
    const char *jmeno;
    const char *text;
} Den;

static const Den dennik[] = {
    { 1,  1,  "Nový rok",           "Jak na Nový rok, tak po celý rok." },
    { 1,  1,  "Nový rok",           "Na Nový rok o slepičí krok." },
    { 1,  6,  "Tři králové",        "Na Tři krále o krok dále." },
    { 2,  2,  "Hromnice",           "Na Hromnice o hodinu více." },
    { 2,  2,  "Hromnice",           "Vlhké Hromnice – hospodářova radost, mrazivé – starost." },
    { 2,  2,  "Hromnice",           "Zelené Hromnice – bílé Velikonoce." },
    { 4,  24, "svatý Jiří",         "Na svatého Jiří vylézají hadi a štíři." },
    { 4,  24, "svatý Jiří",         "Osvítí-li svatý Jiří zelené osení, bude úrodný rok." },
    { 6,  29, "svatý Petr a Pavel", "Petr rozsévá houby, Pavel myši, když prší." },
    { 11, 11, "svatý Martin",       "Jaký den svatého Martina, taková též bude zima." },
    { 11, 11, "svatý Martin",       "Martin a Kateřina na blátě, Vánoce na ledě." },
    { 11, 22, "svatá Cecílie",      "Svatá Cecílie hroudy v poli sněhem kryje." },
    { 11, 25, "svatá Kateřina",     "Svatá Kateřina strčí housle do komína." },
    { 11, 25, "svatá Kateřina",     "Kateřina na ledě, Vánoce na blátě." },
    { 11, 25, "svatá Kateřina",     "Jaké počasí na svatou Kateřinu, takové jest v příštím lednu." },
    { 11, 30, "svatý Ondřej",       "Na svatého Ondřeje zem se ještě ohřeje." },
    { 11, 30, "svatý Ondřej",       "Mosty co Martin staví, Ondřej splaví." },
    { 12, 6,  "svatý Mikuláš",      "Svatý Mikuláš splachuje břehy." },
    { 12, 13, "svatá Lucie",        "Svatá Lucie, noci upije a dne nepřidá." },
    { 12, 24, "Štědrý den",         "Na Adama a Evu čekejte oblevu." },
    { 12, 24, "Štědrý den",         "Padá-li o Štědrý večer sníh, urodí se chmel." },
    { 12, 25, "Boží hod vánoční",   "Na Boží narození o bleší převalení." }
};

enum {
    N_KONDICE = (int)(sizeof(kondice) / sizeof(kondice[0])),
    N_APODOSA = (int)(sizeof(apodosa) / sizeof(apodosa[0])),
    N_DENNIK = (int)(sizeof(dennik) / sizeof(dennik[0])),
    MAX_DECK = N_KONDICE * N_APODOSA
};

typedef struct {
    int rok;
    int mesic;
    int den;
} Datum;

static uint64_t stav = UINT64_C(0x9e3779b97f4a7c15);

/* SplitMix64: rychlý, kvalitní, deterministický napříč architekturami. */
static uint64_t dalsi(void)
{
    uint64_t z = (stav += UINT64_C(0x9e3779b97f4a7c15));
    z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
    return z ^ (z >> 31);
}

/* Lemireovo mitigování modulové zaujatosti, bez zbytečného % v horké cestě. */
static uint32_t nahoda_below(uint32_t horni)
{
    uint32_t prah = (uint32_t)(0u - horni) % horni;
    uint64_t m;

    do {
        /* Lemire pro 32 bitů: nutně použít 32bitový vstup, jinak
         * m >> 32 může překročit horní mez. */
        uint32_t x = (uint32_t)(dalsi() >> 32);
        m = (uint64_t)x * (uint64_t)horni;
    } while ((uint32_t)m < prah);

    return (uint32_t)(m >> 32);
}

static void zamichej(uint32_t *deck, size_t n)
{
    size_t i;

    for (i = n; i > 1; i--) {
        uint32_t j = nahoda_below((uint32_t)i);
        uint32_t tmp = deck[i - 1];
        deck[i - 1] = deck[j];
        deck[j] = tmp;
    }
}

static void sestav_deck(uint32_t *deck, size_t *n, int filter)
{
    size_t pocet = 0;
    int i, j;

    for (i = 0; i < N_KONDICE; i++) {
        if (filter >= 0 && (int)kondice[i].tema != filter)
            continue;
        for (j = 0; j < N_APODOSA; j++) {
            int stejne = (int)apodosa[j].tema == (int)kondice[i].tema;
            if (!stejne && !apodosa[j].univerzalni)
                continue;
            deck[pocet++] = (uint32_t)(i * N_APODOSA + j);
        }
    }
    *n = pocet;
    zamichej(deck, pocet);
}

static void napoveda(FILE *f, const char *prog)
{
    fprintf(f,
        "použití: %s [-n N] [-s SEED] [-t TEMA] [-d DATE] [-l] [-h] [-v]\n"
        "  -n N     počet pranostik (1..%d, výchozí 8)\n"
        "  -s SEED  uint64 seed (desítkově nebo 0x); 'now' = hodiny\n"
        "  -t TEMA  filtr: sit, kalendar, byro, hardware, doma\n"
        "  -d DATE  RRRR-MM-DD, D.M.[RRRR] nebo 'today'\n"
        "  -l       výpis témat\n"
        "  -h       tato nápověda\n"
        "  -v       verze\n",
        prog, MAX_POCET);
}

static int parse_pocet(const char *s, int *out)
{
    char *konec;
    long v;

    errno = 0;
    v = strtol(s, &konec, 10);
    if (errno != 0 || konec == s || *konec != '\0' || v < 1 || v > MAX_POCET)
        return -1;
    *out = (int)v;
    return 0;
}

static int parse_seed(const char *s, uint64_t *out)
{
    char *konec;
    unsigned long long v;

    if (strcmp(s, "now") == 0) {
        *out = (uint64_t)time(NULL) ^ ((uint64_t)clock() << 32);
        return 0;
    }
    if (s[0] == '-' || s[0] == '+')
        return -1;
    errno = 0;
    v = strtoull(s, &konec,
                 (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) ? 16 : 10);
    if (errno != 0 || konec == s || *konec != '\0')
        return -1;
    *out = (uint64_t)v;
    return 0;
}

static int parse_tema(const char *s, int *out)
{
    size_t i;

    for (i = 0; i < T_COUNT; i++) {
        if (strcmp(s, nazvy_temat[i]) == 0) {
            *out = (int)i;
            return 0;
        }
    }
    return -1;
}

/* Načte 1..max číslic; min musí být alespoň 1. */
static int precti_cisla(const char *s, size_t *idx, int min, int max, int *out)
{
    size_t zac = *idx;
    int v = 0;

    while (s[*idx] && isdigit((unsigned char)s[*idx])) {
        if ((int)(*idx - zac) >= max)
            return -1;
        v = v * 10 + (s[*idx] - '0');
        (*idx)++;
    }
    if ((int)(*idx - zac) < min)
        return -1;
    *out = v;
    return 0;
}

static int platne_datum(int rok, int mesic, int den)
{
    static const int delka_mesice[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int maxden;

    if (mesic < 1 || mesic > 12 || den < 1 || rok < 1)
        return -1;
    maxden = delka_mesice[mesic - 1];
    if (mesic == 2 && rok % 4 == 0 && (rok % 100 != 0 || rok % 400 == 0))
        maxden = 29;
    return den <= maxden ? 0 : -1;
}

/* Přijímá RRRR-MM-DD, D.M., DD.MM., volitelně s rokem (D.M.RRRR).
 * Bez roku se pro kontrolu 29. února použije přestupný rok 2024. */
static int parse_date(const char *s, Datum *out)
{
    size_t i = 0;
    int a, b, c;

    if (strcmp(s, "today") == 0) {
        time_t t = time(NULL);
        struct tm *m = t != (time_t)-1 ? localtime(&t) : NULL;

        if (m == NULL)
            return -1;
        out->rok = m->tm_year + 1900;
        out->mesic = m->tm_mon + 1;
        out->den = m->tm_mday;
        return 0;
    }

    if (!isdigit((unsigned char)s[0]))
        return -1;

    if (precti_cisla(s, &i, 4, 4, &a) == 0 && s[i] == '-') {
        i++;
        if (precti_cisla(s, &i, 2, 2, &b) == 0 && s[i] == '-') {
            i++;
            if (precti_cisla(s, &i, 2, 2, &c) == 0 && s[i] == '\0' &&
                platne_datum(a, b, c) == 0) {
                out->rok = a;
                out->mesic = b;
                out->den = c;
                return 0;
            }
        }
    }

    i = 0;
    if (precti_cisla(s, &i, 1, 2, &a) != 0 || s[i] != '.')
        return -1;
    i++;
    if (precti_cisla(s, &i, 1, 2, &b) != 0)
        return -1;
    c = 2024;
    if (s[i] == '.') {
        i++;
        if (s[i] != '\0') {
            if (precti_cisla(s, &i, 4, 4, &c) != 0)
                return -1;
            if (s[i] == '.')
                i++;
        }
    }
    if (s[i] != '\0' || platne_datum(c, b, a) != 0)
        return -1;
    out->rok = c;
    out->mesic = b;
    out->den = a;
    return 0;
}

static int prvni_den(int mesic, int den)
{
    int i;

    for (i = 0; i < N_DENNIK; i++) {
        if (dennik[i].mesic == mesic && dennik[i].den == den)
            return i;
    }
    return -1;
}

static int pocet_dnu(int mesic, int den)
{
    int i, n = 0;

    for (i = 0; i < N_DENNIK; i++) {
        if (dennik[i].mesic == mesic && dennik[i].den == den)
            n++;
    }
    return n;
}

static void vypis_den(const Datum *d)
{
    int prvy = prvni_den(d->mesic, d->den);
    int n;

    if (prvy < 0)
        return;
    n = pocet_dnu(d->mesic, d->den);
    prvy += n > 1 ? (int)nahoda_below((uint32_t)n) : 0;
    printf("%02d.%02d. %s: %s\n", d->den, d->mesic,
           dennik[prvy].jmeno, dennik[prvy].text);
}

int main(int argc, char **argv)
{
    uint32_t deck[MAX_DECK];
    size_t deck_len = 0, idx = 0;
    Datum datum = { 0, 0, 0 };
    int pocet = 8, filter = -1, ma_datum = 0;
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            if (parse_pocet(argv[++i], &pocet) != 0) {
                fprintf(stderr, "pranostiky: neplatný počet: %s\n", argv[i]);
                return 2;
            }
        } else if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) {
            if (parse_seed(argv[++i], &stav) != 0) {
                fprintf(stderr, "pranostiky: neplatný seed: %s\n", argv[i]);
                return 2;
            }
        } else if (strcmp(argv[i], "-t") == 0 && i + 1 < argc) {
            if (parse_tema(argv[++i], &filter) != 0) {
                fprintf(stderr, "pranostiky: neplatné téma: %s\n", argv[i]);
                return 2;
            }
        } else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            if (parse_date(argv[++i], &datum) != 0) {
                fprintf(stderr, "pranostiky: neplatné datum: %s\n", argv[i]);
                return 2;
            }
            ma_datum = 1;
        } else if (strcmp(argv[i], "-l") == 0) {
            size_t t;
            for (t = 0; t < T_COUNT; t++)
                printf("%s%s", t ? " " : "", nazvy_temat[t]);
            putchar('\n');
            return 0;
        } else if (strcmp(argv[i], "-h") == 0) {
            napoveda(stdout, argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-v") == 0) {
            puts("pranostiky 2.1.0");
            return 0;
        } else {
            fprintf(stderr, "pranostiky: neznámý nebo neúplný argument: %s\n", argv[i]);
            napoveda(stderr, argv[0]);
            return 2;
        }
    }

    if (ma_datum && prvni_den(datum.mesic, datum.den) >= 0) {
        vypis_den(&datum);
        if (ferror(stdout))
            return 1;
        pocet--;
    }

    if (pocet == 0)
        return 0;

    sestav_deck(deck, &deck_len, filter);
    if (deck_len == 0) {
        fputs("pranostiky: prázdný model\n", stderr);
        return 1;
    }

    for (i = 0; i < pocet; i++) {
        uint32_t p;
        size_t k, a;

        if (idx == deck_len) {
            zamichej(deck, deck_len);
            idx = 0;
        }
        p = deck[idx++];
        k = (size_t)(p / (uint32_t)N_APODOSA);
        a = (size_t)(p % (uint32_t)N_APODOSA);
        printf("%s, %s\n", kondice[k].text, apodosa[a].text);
    }

    return ferror(stdout) ? 1 : 0;
}
