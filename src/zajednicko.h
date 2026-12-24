#ifndef ZAJEDNICKO_H
#define ZAJEDNICKO_H

#include <stddef.h>

/* Zajednički tipovi koje koriste svi moduli.
 *
 * Dogovor:
 * - novac čuvamo u feninzima, u tipu long (10,00 KM je 1000),
 * - svaki zapis ima svoj id koji se nikad ne mijenja,
 * - funkcije koje mogu ne uspjeti vraćaju 1 za uspjeh, a 0 za neuspjeh. */

#define DUZINA_TEKSTA 100

typedef struct {
    int dan;
    int mjesec;
    int godina;
} Datum;

/* ---------- Stanja ---------- */

typedef enum {
    UGOVOR_OTVOREN,
    UGOVOR_ZATVOREN
} StanjeUgovora;

typedef enum {
    KAMPANJA_NACRT,
    KAMPANJA_AKTIVNA,
    KAMPANJA_ZAVRSENA
} StanjeKampanje;

typedef enum {
    OGLAS_PLANIRAN,
    OGLAS_AKTIVAN,
    OGLAS_ZAVRSEN,
    OGLAS_OTKAZAN
} StanjeOglasa;

/* ---------- Zapisi ---------- */

/* Jedan zapis je jedan ugovor. Ako klijent ima više ugovora,
 * ima i više zapisa s istom šifrom klijenta. */
typedef struct {
    int id;                         /* oznaka ugovora */
    int sifraKlijenta;
    char naziv[DUZINA_TEKSTA];
    char kontakt[DUZINA_TEKSTA];
    char djelatnost[DUZINA_TEKSTA];
    char brojUgovora[DUZINA_TEKSTA];
    Datum pocetak;
    Datum kraj;
    long vrijednost;                /* u feninzima */
    StanjeUgovora stanje;
} Klijent;

typedef struct {
    int id;
    int ugovorId;                   /* id iz strukture Klijent */
    char naziv[DUZINA_TEKSTA];
    char cilj[DUZINA_TEKSTA];
    Datum pocetak;
    Datum kraj;
    long budzet;                    /* u feninzima */
    StanjeKampanje stanje;
} Kampanja;

/* Jedan zapis je jedna cijena kanala. Kada se cijena promijeni,
 * dodajemo novi zapis s istom šifrom kanala i novim datumom. */
typedef struct {
    int id;                         /* oznaka zapisa o cijeni */
    int sifraKanala;
    char naziv[DUZINA_TEKSTA];
    char vrstaMedija[DUZINA_TEKSTA];
    char ciljnaPublika[DUZINA_TEKSTA];
    long cijenaKlika;               /* u feninzima */
    Datum datumPrimjene;
    int dostupan;                   /* 1 = dostupan, 0 = povučen */
} Kanal;

typedef struct {
    int id;
    int kampanjaId;                 /* id iz strukture Kampanja */
    int sifraKanala;                /* sifraKanala iz strukture Kanal */
    char naslov[DUZINA_TEKSTA];
    Datum pocetak;
    Datum kraj;
    long cijenaKlika;               /* cijena sačuvana za ovaj oglas */
    long limit;                     /* u feninzima */
    StanjeOglasa stanje;
} Oglas;

typedef struct {
    int id;
    int oglasId;                    /* id iz strukture Oglas */
    Datum datum;
    int prikazi;
    int klikovi;
    int kupovine;
    long prihod;                    /* u feninzima */
    char napomena[DUZINA_TEKSTA];
} Ucinak;

/* ---------- Nizovi zapisa ----------
 * broj      = koliko zapisa trenutno imamo
 * kapacitet = za koliko zapisa smo zauzeli memoriju */

typedef struct {
    Klijent *niz;
    size_t broj;
    size_t kapacitet;
} ListaKlijenata;

typedef struct {
    Kampanja *niz;
    size_t broj;
    size_t kapacitet;
} ListaKampanja;

typedef struct {
    Kanal *niz;
    size_t broj;
    size_t kapacitet;
} ListaKanala;

typedef struct {
    Oglas *niz;
    size_t broj;
    size_t kapacitet;
} ListaOglasa;

typedef struct {
    Ucinak *niz;
    size_t broj;
    size_t kapacitet;
} ListaUcinaka;

/* Svi podaci programa na jednom mjestu. Pravimo ih u main.c,
 * a svaki modul dobija pokazivač na njih. */
typedef struct {
    ListaKlijenata klijenti;
    ListaKampanja kampanje;
    ListaKanala kanali;
    ListaOglasa oglasi;
    ListaUcinaka ucinci;
    int imaIzmjena;                 /* 1 ako nešto nije spremljeno */
} Podaci;

#endif
