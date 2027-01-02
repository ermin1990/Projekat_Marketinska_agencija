# Evidencija testiranja

## Marketinska agencija i budzet kampanje

## 1. Zaduzenja

- Oglasi i plan objava
- Provjera datoteka i veza medju zapisima
- Priprema probnih podataka
- Testiranje funkcionalnosti
- Provjera dinamicke memorije

## 2. Okruzenje za testiranje

- Operativni sistem: macOS
- Programsko okruzenje: Visual Studio Code
- Programski jezik: C
- Standard: C17
- Kompajler: Clang
- Provjera memorije: AddressSanitizer

## 3. Kompajliranje programa

Program je uspjesno kompajliran nakon preuzimanja
najnovijih izmjena sa zajednicke main grane.

Nisu prikazane greske niti upozorenja kompajlera.

Rezultat: Uspjesno.

## 4. Priprema probnih podataka

Pripremljeni su sljedeci testni primjeri:

- Ispravni podaci
- Prazna datoteka
- Namjerno ostecena datoteka
- Datoteka sa duplim oznakama
- Datoteka sa nepostojecom vezom
- Podaci za prosirenje dinamickog niza
- Datoteka koja sadrzi samo zaglavlje

Probni podaci nalaze se u folderu probni_podaci.

## 5. Testiranje oglasa i plana objava

| Test | Ocekivani rezultat | Dobijeni rezultat |
|---|---|---|
| Ucitavanje oglasa | Uspjesno ucitavanje | Uspjesno |
| Prikaz svih oglasa | Prikaz 10 oglasa | Uspjesno |
| Pretraga oglasa | Pronadjen ID 41 | Uspjesno, izolovani test |
| Dodjela novog ID-a | Dodijeljen ID 42 | Uspjesno, izolovani test |
| Limit od 501 KM | Odbijeno prekoracenje | Uspjesno, izolovani test |
| Limit od 500 KM | Prihvacen iznos | Uspjesno, izolovani test |
| Limit ispod potrosnje | Odbijena izmjena | Uspjesno, izolovani test |
| Prosirenje niza | Ucitano 10 oglasa | Uspjesno |
| Format datuma | DD.MM.YYYY. | Ispravan |
| Povratak na glavni meni | Uspjesan povratak | Uspjesno |

## 6. Provjera datoteka i veza medju zapisima

| Test | Ocekivani rezultat | Dobijeni rezultat |
|---|---|---|
| Ispravni podaci | Uspjesna provjera | Uspjesno |
| Osteceni datum | Prijavljena greska | Greska u redu 2 |
| Dupla oznaka | Pronadjen dupli ID | Greska u redu 3 |
| Nepostojeca kampanja | Prijavljena neispravna veza | Greska u redu 2 |
| Prazna datoteka | Obrada bez rusenja | Potvrdjeno izolovano |
| Samo zaglavlje | Nema zapisa ucinka | Potvrdjeno izolovano |
| Nastavak rada nakon greske | Povratak na glavni meni | Uspjesno |
| Naziv datoteke i broj reda | Jasan ispis greske | Uspjesno |

## 7. Testiranje ispravnih podataka

Program je uspjesno ucitao:

- 1 ugovor
- 2 kampanje
- 2 cijene kanala
- 1 oglas
- 1 dnevni ucinak

Provjera datoteka uspjesno je izvrsena.

Program je prikazao pregled stanja oglasa
po kampanjama.

Rezultat: Uspjesno.

## 8. Testiranje ostecenih podataka

Prilikom testiranja namjerno ostecene datoteke
program je prepoznao neispravan zapis u drugom
redu datoteke oglas.txt.

Prikazana je poruka o gresci, nakon cega je
program nastavio rad.

Prilikom testiranja duplih oznaka program
je prepoznao ponovljeni ID oglasa u trecem redu.

Prilikom testiranja veza medju zapisima
program je prepoznao da oglas pripada
kampanji koja ne postoji.

Rezultat: Uspjesno.

## 9. Provjera dinamicke memorije

Koristeni alat: AddressSanitizer (ASan).

Provjera je pokrenuta naredbom:

bash probni_podaci/pokreni.sh prosirenje asan

Testirano je ucitavanje i prikazivanje
deset oglasa.

Tokom izvrsavanja testa nisu prijavljene
greske pristupa memoriji.

U prethodnom izolovanom testiranju utvrdjeno
je da je kapacitet dinamickog niza povecan
na 16 mjesta radi cuvanja 10 oglasa.

Program je uspjesno prikazao sve oglase,
izvrsio povratak na glavni meni i zavrsio rad.

Rezultat: Uspjesno za izvrseni test.

## 10. Povezivanje sa ostalim modulima

U zajednickoj verziji projekta testirano je
ucitavanje podataka iz modula:

- Klijenti i ugovori
- Kampanje i budzeti
- Kanali i cjenovnici
- Oglasi i plan objava
- Dnevni ucinak oglasa

Provjereno je prepoznavanje veza izmedju
oglasa, kampanja, kanala i dnevnog ucinka.

Testirane funkcionalnosti oglasa i provjere
datoteka uspjesno rade u zajednickoj verziji
projekta.

## 11. Preostale zavrsne provjere

- Provjera ukupnog broja pronadjenih problema
- Provjera vise nezavisnih gresaka istovremeno
- Zavrsna provjera praznih datoteka na main grani
- Provjera trajnog spremanja i ponovnog ucitavanja
- Testiranje spremanja u nedostupnu mapu
- Zajednicka proba svih funkcionalnosti
- Posebna provjera curenja memorije

## 12. Zakljucak

Izvrsenim testiranjem potvrdjena je ispravnost
testiranih funkcionalnosti modula za oglase
i plan objava, kao i provjere datoteka
i veza medju zapisima.

Program uspjesno ucitava ispravne podatke,
prepoznaje ostecene zapise, duple oznake
i nepostojece veze medju zapisima.

Tokom izvrsenog testiranja dinamicke memorije
nisu prijavljene greske AddressSanitizera.

Testirani dijelovi programa uspjesno rade
sa najnovijom zajednickom verzijom projekta.