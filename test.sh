#!/bin/sh
# Regresní testy deterministického generátoru. POSIX sh, bez závislostí.
set -eu

cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM

testy=0
fail() {
    printf 'FAIL: %s\n' "$1" >&2
    exit 1
}
prosel() { testy=$((testy + 1)); }

# Stejný seed musí dát na všech uzlech bitově stejný výstup.
./pranostiky -n 20 -s 26112619 > "$tmp/a"
./pranostiky -n 20 -s 26112619 > "$tmp/b"
cmp -s "$tmp/a" "$tmp/b" || fail "determinismus pro stejný seed"
prosel

# Jiný seed musí dát jiný výstup.
./pranostiky -n 20 -s 26112620 > "$tmp/c"
if cmp -s "$tmp/a" "$tmp/c"; then fail "různé seedy daly stejný výstup"; fi
prosel

# Počet řádků sedí.
[ "$(wc -l < "$tmp/a")" -eq 20 ] || fail "špatný počet řádků"
prosel

# Každý řádek je kondice, čárka, mezera, apodosa s tečkou.
if grep -qv ', .*\.$' "$tmp/a"; then fail "špatný tvar pranostiky"; fi
prosel

# Před vyčerpáním balíčku (225 párů) se žádný pár neopakuje.
./pranostiky -n 200 -s 7 > "$tmp/d"
if [ -n "$(sort "$tmp/d" | uniq -d)" ]; then fail "duplicity před vyčerpáním balíčku"; fi
prosel

# Po vyčerpání se balíček znova promíchá a stále vychází správný počet.
./pranostiky -n 1000 -s 7 > "$tmp/e"
[ "$(wc -l < "$tmp/e")" -eq 1000 ] || fail "špatný počet při cyklení balíčku"
prosel

# Filtr tématu funguje a zachovává jedinečnost.
./pranostiky -n 40 -t sit -s 11 > "$tmp/f"
[ "$(wc -l < "$tmp/f")" -eq 40 ] || fail "špatný počet s filtrem"
prosel
if [ -n "$(sort "$tmp/f" | uniq -d)" ]; then fail "duplicity s filtrem"; fi
prosel
if grep -qv ', ' "$tmp/f"; then fail "špatný tvar s filtrem"; fi
prosel

# Okrajové, ale platné vstupy.
./pranostiky -n 1 -s 0 > /dev/null || fail "seed 0"
prosel
./pranostiky -n 1 -s 0x2a > /dev/null || fail "hex seed"
prosel
./pranostiky -n 1 -s now > /dev/null || fail "seed now"
prosel
./pranostiky -h > /dev/null || fail "nápověda"
prosel
./pranostiky -v > /dev/null || fail "verze"
prosel
./pranostiky -l > /dev/null || fail "výpis témat"
prosel

# Neplatné vstupy musí skončit chybou, ne tichou opravou.
for args in '-n 0' '-n 1001' '-n x' '-s xyz' '-s -1' '-t nevim' '-q' '-n'; do
    # shellcheck disable=SC2086
    if ./pranostiky $args > /dev/null 2>&1; then
        fail "neplatné argumenty přijaty: $args"
    fi
done
prosel

# Kalendářní režim: -n je celkový počet řádků včetně té první.
./pranostiky -n 1 -d 25.11. -s 7 > "$tmp/k1"
[ "$(wc -l < "$tmp/k1")" -eq 1 ] || fail "-n 1 s -d musí dát jednu řádku"
prosel
grep -q '^25\.11\. svatá Kateřina: ' "$tmp/k1" || fail "chybí pranostika vázaná ke dni"
prosel
[ "$(./pranostiky -n 6 -d 11.11. -s 7 | wc -l)" -eq 6 ] || fail "špatný počet řádků s -d"
prosel

# Všechny přijímané formáty data musí dát stejný výstup.
./pranostiky -n 3 -d 2026-11-25 -s 3 > "$tmp/k2"
./pranostiky -n 3 -d 25.11.2026 -s 3 > "$tmp/k3"
./pranostiky -n 3 -d 25.11. -s 3 > "$tmp/k4"
cmp -s "$tmp/k2" "$tmp/k3" || fail "ISO a český formát data se liší"
prosel
cmp -s "$tmp/k3" "$tmp/k4" || fail "rok v českém formátu změnil výstup"
prosel

# Stejný seed a datum dají stejný výstup, různý seed vybere jinou variantu.
./pranostiky -n 4 -d 11.11. -s 99 > "$tmp/k5"
./pranostiky -n 4 -d 11.11. -s 99 > "$tmp/k6"
cmp -s "$tmp/k5" "$tmp/k6" || fail "determinismus s -d"
prosel
./pranostiky -n 1 -d 25.11. -s 0 > "$tmp/k7"
./pranostiky -n 1 -d 25.11. -s 3 > "$tmp/k8"
if cmp -s "$tmp/k7" "$tmp/k8"; then fail "seed neovlivnil výběr varianty"; fi
prosel

# 'today' funguje; den bez záznamu se chová jako běžný běh.
[ "$(./pranostiky -n 3 -d today -s 7 | wc -l)" -eq 3 ] || fail "today"
prosel
./pranostiky -n 3 -d 7.7. -s 7 > "$tmp/k9"
./pranostiky -n 3 -s 7 > "$tmp/k10"
cmp -s "$tmp/k9" "$tmp/k10" || fail "neznámý den musí spadnout na výchozí režim"
prosel

# Přestupný rok a neplatná data.
./pranostiky -n 1 -d 2024-02-29 > /dev/null || fail "platný přestupný den"
prosel
./pranostiky -n 1 -d 29.2. > /dev/null || fail "29.2. bez roku"
prosel
for args in '-d 29.2.2025' '-d 2026-02-29' '-d 32.1.' '-d 2026-13-01' '-d 1.1.26' '-d dnes' '-d'; do
    # shellcheck disable=SC2086
    if ./pranostiky $args > /dev/null 2>&1; then
        fail "neplatné datum přijato: $args"
    fi
done
prosel

printf 'OK: pranostiky prošly %s testy\n' "$testy"
