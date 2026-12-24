# Marketinška agencija i budžet kampanje

Grupni projekat iz predmeta **Osnove programiranja**, Grupa 3. Pišemo ga u jeziku C (standard C17), a cijeli program radi u terminalu.

## O čemu se radi

Klijent je odobrio 1.000 KM za promociju festivala. Jedan kanal ima najviše klikova, drugi donosi najviše kupovina, a treći još nije potrošio svoj dio budžeta. Gdje objaviti sljedeći oglas?

Naš program pomaže agenciji da na to odgovori. Povezuje ugovorene budžete, plan objava i stvarne rezultate, pa se od zbirnog izvještaja može doći do pojedinačne objave i vidjeti kako je izračunat svaki iznos.

Pritom razlikujemo tri stvari:

- **odobrena sredstva**: koliko je klijent ugovorio,
- **raspoređena sredstva**: koliko smo namijenili oglasima,
- **stvarnu potrošnju**: koliko su klikovi zaista koštali.

## Ko šta radi

| Opcija u meniju | Zadužena osoba | Datoteke | Grana |
|---|---|---|---|
| 1. Klijenti i ugovori | Ermin Selimović | `klijent.c`, `klijent.h` | `ermin-klijenti-ugovori` |
| 2. Kampanje i budžeti | Damir Kanić | `kampanja.c`, `kampanja.h` | `damir-kampanje-budzeti` |
| 3. Kanali i cjenovnici | Suljo Ćatić | `kanal.c`, `kanal.h` | `suljo-kanali-cjenovnici` |
| 4. Oglasi i plan objava | Kenan Gurda | `oglas.c`, `oglas.h` | `kenan-oglasi-plan-objava` |
| 5. Dnevni učinak oglasa | Muamer Kuralić | `ucinak.c`, `ucinak.h` | `muamer-dnevni-ucinak` |

Pored svog modula, svako radi i jedan zajednički dio:

| Zajednički dio | Zadužena osoba |
|---|---|
| Glavni meni i izlaz iz programa (0) | Ermin Selimović |
| Zajedničke funkcije za unos | Damir Kanić |
| Izvoz filtriranih zapisa (7) | Suljo Ćatić |
| Provjera datoteka i veza među zapisima (8) | Kenan Gurda |
| Zbirni izvještaj (6) | Muamer Kuralić |

Predstavnik grupe je Ermin Selimović. On usklađuje nazive funkcija i vodi zajedničku probu.

## Šta radi koji modul

**Klijenti i ugovori.** Vodi klijente i njihove ugovore, traži ih po nazivu, djelatnosti i periodu važenja, te pokazuje koliko ugovorenog novca još nije raspoređeno. Ugovor se ne može smanjiti ispod zbira budžeta njegovih kampanja.

**Kampanje i budžeti.** Prati kampanju od nacrta do završetka. Omogućava prijenos novca između dvije aktivne kampanje iz istog ugovora i upozorava kada je ostalo manje od 10 % neraspoređenog budžeta.

**Kanali i cjenovnici.** Čuva historiju cijena klika za svaki kanal, pronalazi cijenu koja je važila na određeni datum i računa koliko se cijelih klikova može platiti zadanim budžetom.

**Oglasi i plan objava.** Raspoređuje oglase po datumima i kanalima, pamti cijenu koja važi na prvi dan oglasa i pazi da zbir limita ne pređe budžet kampanje.

**Dnevni učinak oglasa.** Bilježi prikaze, klikove, kupovine i prihod za svaki dan. Iz toga računa trošak, rangira kanale prema trošku po kupovini i prikazuje matricu potrošnje po kanalima i datumima.

## Kako pokrenuti program

Potreban je kompajler `gcc` ili `clang`. U glavnoj mapi projekta pokrenite:

```bash
gcc -std=c17 -Wall -Wextra -pedantic src/*.c -o agencija
```

Zatim na macOS-u i Linuxu:

```bash
./agencija
```

Na Windowsu:

```bash
.\agencija.exe
```

Na macOS-u i Linuxu može i kraće, naredbom `make pokreni`. Ako se na Windowsu naša slova ne prikazuju kako treba, prije pokretanja upišite `chcp 65001`.

> Projekat je tek počeo. Glavni meni radi, a module dodajemo jedan po jedan.

## Kako radimo

Grana `main` uvijek treba da se može kompajlirati i pokrenuti. Zato niko ne piše direktno u nju, nego svako radi na svojoj grani.

1. U VS Codeu izaberite **Clone Git Repository** i otvorite projekat.
2. Kliknite na naziv grane u donjem lijevom uglu i izaberite svoju granu.
3. Prije rada preuzmite novosti iz `main`. U prikazu **Source Control** otvorite **⋯ → Pull, Push → Fetch**, zatim **⋯ → Branch → Merge** i izaberite `origin/main`.
4. Uzmite zadatak iz kartice **Issues** na GitHubu i radite ga u manjim koracima.
5. Kada nešto proradi, napišite kratku poruku, kliknite **Commit**, pa **Sync Changes**.
6. Kada je zadatak gotov i program se kompajlira bez upozorenja, na GitHubu otvorite **pull request** prema `main`. U opis upišite `Closes #broj` i zadatak će se sam zatvoriti nakon spajanja.
7. Neka bar još jedna osoba pogleda izmjene prije spajanja. Tako svi upoznajemo cijeli program, što nam treba i za odbranu.

Vašu granu nemojte brisati nakon spajanja, jer na njoj radite do kraja projekta. Spajajte često: lakše je riješiti pet malih konflikata nego jedan veliki pred predaju.

## Pravila kojih se svi držimo

- Novac čuvamo u feninzima, kao cijeli broj. Zaokružujemo tek pri prikazu.
- Svaki zapis ima trajnu brojčanu oznaku i preko nje se povezuje s drugim zapisima.
- Svaki modul ima dodavanje, pregled, pretragu po oznaci, izmjenu, brisanje, filtriranje i sortiranje.
- Unos čitamo pomoću `fgets`, a cijele brojeve pretvaramo pomoću `strtol`.
- Rezultat funkcije `realloc` prvo ide u privremeni pokazivač. Sve što zauzmemo, oslobodimo pomoću `free`.
- Prije izmjene prikazujemo staru i novu vrijednost, a korisnik uvijek može odustati.
- Podatke čuvamo u mapi `podaci`, u datotekama s poljima odvojenim tabulatorom. Prvi red sadrži nazive polja.
- Izmjene prvo upisujemo u privremenu datoteku. Ako spremanje ne uspije, ostaje prethodno stanje.
- Ne koristimo apsolutne putanje, da program radi na svakom računaru.

## Kako su podaci povezani

Sve strukture su u datoteci `src/zajednicko.h`. Zapise povezujemo brojevima:

| Zapis | Povezan je sa | Preko polja |
|---|---|---|
| `Kampanja` | ugovorom (`Klijent`) | `ugovorId` |
| `Oglas` | kampanjom | `kampanjaId` |
| `Oglas` | kanalom | `sifraKanala` |
| `Ucinak` | oglasom | `oglasId` |

- Jedan zapis `Klijent` je jedan ugovor. Klijent s dva ugovora ima dva zapisa s istom šifrom klijenta.
- Jedan zapis `Kanal` je jedna cijena. Kada se cijena promijeni, dodajemo novi zapis s istom šifrom kanala.
- Struktura `Podaci` drži sve nizove na jednom mjestu. Pravimo je u `main.c`, a moduli dobijaju pokazivač na nju.
- Nazivi zajedničkih funkcija su u `.h` datotekama. Ako neko treba promijeniti naziv ili parametre, prvo se dogovorimo.
- Pišemo jednostavan kod koji svako od nas može objasniti na odbrani.

## Provjere prije predaje

Krećemo od ugovora na 1.000 KM za maj, kampanje A sa 600 KM i kampanje B sa 400 KM. U kampanji A je oglas 41 s limitom od 100 KM i cijenom klika od 0,40 KM.

| Modul | Šta pokušavamo | Šta očekujemo |
|---|---|---|
| Klijenti i ugovori | Smanjiti ugovor na 990 KM | Program javlja da nedostaje 10,00 KM i ugovor ostaje na 1.000 KM |
| Kampanje i budžeti | Iz A u B prenijeti 501 KM, pa 500 KM | Prvi prijenos se odbija, a nakon drugog budžeti su 100 KM i 900 KM |
| Kanali i cjenovnici | Od 15. maja povećati cijenu klika na 0,50 KM | Oglas 41 zadržava 0,40 KM, a novi oglas od 15. maja dobija 0,50 KM |
| Oglasi i plan objava | U kampanju A dodati oglas s limitom od 501 KM | Program odbija oglas jer bi zbir prešao budžet za 1,00 KM |
| Dnevni učinak oglasa | Promijeniti 100 klikova na 150, pa na 251 | Prva ispravka daje 60,00 KM, a druga se odbija jer bi koštala 100,40 KM |

## Organizacija projekta

```text
├── src/            izvorni kod i zaglavlja
├── Makefile        prečice za kompajliranje i pokretanje
└── README.md       ovaj dokument
```

Probne podatke, primjere izvještaja i evidenciju testiranja dodajemo kako projekat bude napredovao.
