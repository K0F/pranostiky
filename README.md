# PRANOSTIKY // deterministický generátor pro 21. století

Malý offline generátor pranostik v čistém C99. Žádné síťové volání,
žádné účty, žádné souhlasování s podmínkami, žádné modely v cloudu.

## Sestavení a test

```sh
make
make test
```

Kompilace probíhá s `-Wall -Wextra -Werror -pedantic`. Binárka `pranostiky`
je ignorována gitem.

## Model v2

Původní model byl náhodný výběr z 10 předpokladů a 10 pokračování:
100 kombinací, brzké duplicity a občas sémický rozpad. Nový model pracuje
s **tématy a balíčkem**:

- 25 kondicí a 29 apodos v pěti tématech: `sit`, `kalendar`, `byro`,
  `hardware`, `doma`.
- Apodosa se páří jen s kondicí svého tématu; čtyři apodosity jsou
  univerzální a pasují kamkoli. Dohromady 225 koherentních párů.
- Všechny přípustné páry se před výpisem deterministicky promíchají
  Fisher–Yatesem, takže se **žádný pár neopakuje, dokud se balíček
  nevyčerpá**. Poté se balíček znovu promíchá.
- Náhodnost zajišťuje SplitMix64 s Lemireovým potlačením modulové
  zaujatosti. Stejný seed dává bitově stejný výstup na všech uzlech.

K tomu je připojena **kalendární vrstva**: 22 ověřených lidových
pranostik vázaných ke 13 pevným dnům (1. 1. až 25. 12.). Při `-d DATE`
se jedna z nich — vybraná podle seedu — vypíše jako první řádek.
Pohyblivé svátky nejsou zahrnuty, protože bez computu by šlo o házení
kalendářem, nikoli o pranostiku.

Seedy z verze 1 nejsou zpětně kompatibilní — změnila se jak náhodná
posloupnost, tak korpus.

## Použití

```sh
./pranostiky [-n N] [-s SEED] [-t TEMA] [-d DATE] [-l] [-h] [-v]
```

- `-n N` — **celkový** počet řádků, výchozí 8, rozsah 1–1000.
- `-s SEED` — uint64 seed v desítkové (`26112619`) nebo hex (`0x2a`)
  formě. Speciální hodnota `now` použije hodiny, tedy na každém uzlu
  jiný výstup. Výchozí seed je konstanta, takže výchozí běh je
  reprodukovatelný. Seed také vybírá variantu, má-li den více pranostik.
- `-t TEMA` — omezí generované řádky na jedno téma
  (`./pranostiky -l` vypíše seznam). Kalendární pranostika zůstává.
- `-d DATE` — datum ve formátu `RRRR-MM-DD`, `D.M.` / `DD.MM.`
  nebo `D.M.RRRR` / `DD.MM.RRRR`, případně slovo `today`. Bez roku se
  pro kontrolu 29. února počítá s přestupným rokem 2024. Den bez záznamu
  se chová stejně jako běh bez `-d`.
- `-l`, `-h`, `-v` — seznam témat, nápověda, verze.

Neplatné argumenty končí chybou s návratovým kódem 2, ne tichým
orezáním na jinou hodnotu.

Seed lze zakódovat datum i hodinu. Událost z 26. 11. 2026 v 19:00:

```sh
./pranostiky -n 14 -s 26112619
./pranostiky -n 14 -t sit -s 26112619
```

Datum lze přidat, aby se pranostika vázala ke konkrétnímu dni:

```sh
$ ./pranostiky -n 2 -d 11.11. -s 7
11.11. svatý Martin: Jaký den svatého Martina, taková též bude zima.
Zamrzne-li voda v hadici dřív než v konvici, konektor zůstane v zemi a bude se tvářit, že je to záměr.

$ ./pranostiky -n 1 -d 2026-11-25 -s 7
25.11. svatá Kateřina: Kateřina na ledě, Vánoce na blátě.
```

Pokryté dny: `1. 1.` Nový rok, `6. 1.` Tři králové, `2. 2.` Hromnice,
`24. 4.` svatý Jiří, `29. 6.` svatý Petr a Pavel, `11. 11.` svatý Martin,
`22. 11.` svatá Cecílie, `25. 11.` svatá Kateřina, `30. 11.` svatý Ondřej,
`6. 12.` svatý Mikuláš, `13. 12.` svatá Lucie, `24. 12.` Štědrý den
a `25. 12.` Boží hod vánoční.

## Proč

Stará pranostika předpovídala počasí. Nová předpovídá, co s počasím
udělá software: bílou vločku označí za chybu snímání, jaro vyhlásí
algoritmus a teplou bundu nabídne předplatné s automatickým obnovením.
PTP grandmaster přitom padne těsně před půlnocí a kvas pošle pozdrav
z roku devatenáct set osmnáct. Fyzika se ptá, byrokracie odpovídá.

## Licence

CC0 1.0 Universal. viz `LICENSE`.
