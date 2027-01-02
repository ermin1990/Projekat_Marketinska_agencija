# Evidencija testiranja

## Kenan Gurda

### 1. Oglasi i plan objava

| Test | Ocekivani rezultat | Dobijeni rezultat |
|---|---|---|
| Ucitavanje oglasa | Uspjesno ucitavanje | Uspjesno |
| Pretraga po ID-u 41 | Oglas pronadjen | Uspjesno |
| Dodjela novog ID-a | Dodjela oznake 42 | Uspjesno |
| Limit od 501 KM | Odbijanje prekoracenja budzeta | Uspjesno |
| Limit od 500 KM | Prihvatanje iznosa | Uspjesno |
| Limit ispod potrosnje | Odbijanje izmjene | Uspjesno |
| Prosirenje dinamickog niza | Ucitavanje 10 oglasa | Uspjesno |

### 2. Provjera datoteka i veza medju zapisima

| Test | Ocekivani rezultat | Dobijeni rezultat |
|---|---|---|
| Ispravni podaci | Uspjesno ucitavanje | Uspjesno |
| Osteceni datum | Prijavljena greska u redu 2 | Uspjesno |
| Dupla oznaka | Prijavljen dupli ID | Uspjesno |
| Nepostojeca kampanja | Prijavljena neispravna veza | Uspjesno |
| Prazna datoteka | Obrada greske bez rusenja | Uspjesno |
| Datoteka samo sa zaglavljem | Ucitano 0 zapisa ucinka | Uspjesno |

### 3. Provjera dinamicke memorije

Koristeni alat: AddressSanitizer (ASan)

Tokom izolovanog testiranja nisu prijavljene
greske pristupa memoriji.

Uspjesno je ucitano 10 oglasa, a kapacitet
dinamickog niza povecan je na 16 mjesta.

Provjereni su postupci alokacije, prosirivanja
i oslobadjanja dinamicke memorije.

### 4. Zakljucak

Izvrseni izolovani testovi pokazali su ispravan
rad testiranih funkcionalnosti za oglase,
provjeru podataka i kontrolu budzeta.

Zavrsno testiranje svih modula zajedno,
provjera spremanja podataka, ukupnog broja
prijavljenih problema i curenja memorije
potrebno je potvrditi na najnovijoj verziji
zajednickog projekta.