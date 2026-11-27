# PRANOSTIKY // deterministický generátor pro 21. století

Malý offline generátor pranostik v čistém C99. Vezme deset předpokladů
a deset pokračování, přidá deterministický xorshift64 a vrátí větu, která
se hodí do konzdatu, na plotr nebo do radiátoru. Žádné síťové volání,
žádné účty, žádné souhlasování s podmínkami.

## Sestavení

```sh
make
```

Kompilace probíhá s `-Wall -Wextra -Werror`. Binárka `pranostiky` je
ignorována gitem.

## Použití

```sh
./pranostiky [-n N] [-s SEED]
```

- `-n N` — počet řádků, výchozí 8, maximum 1000.
- `-s SEED` — počáteční stav generátoru; výchozí je konstanta xorshift64.

Seed lze zakódovat datum i hodinu. Událost z 26. 11. 2026 v 19:00:

```sh
./pranostiky -n 14 -s 26112619
```

Stejný seed dává na t520, bazině i boxC stejný výsledek. To je celá
magie: pranostika přežije výpadek cloudu i výpadek proudu.

## Proč

Stará pranostika předpovídala počasí. Nová předpovídá, co s počasím
udělá software: bílou vločku označí za chybu snímání, jaro vyhlásí
algoritmus a teplou bundu nabídne předplatné s automatickým obnovením.

## Licence

CC0 1.0 Universal. viz `LICENSE`.
