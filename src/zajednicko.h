#ifndef ZAJEDNICKO_H
#define ZAJEDNICKO_H

#include <stddef.h>

#define DUZINA_TEKSTA 100

typedef struct {
    int dan;
    int mjesec;
    int godina;
} Datum;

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

typedef struct {
    int id;
    int sifraKlijenta;
    char naziv[DUZINA_TEKSTA];
    char kontakt[DUZINA_TEKSTA];
    char djelatnost[DUZINA_TEKSTA];
    char brojUgovora[DUZINA_TEKSTA];
    Datum pocetak;
    Datum kraj;
    long vrijednost;
    StanjeUgovora stanje;
} Klijent;

typedef struct {
    int id;
    int ugovorId;
    char naziv[DUZINA_TEKSTA];
    char cilj[DUZINA_TEKSTA];
    Datum pocetak;
    Datum kraj;
    long budzet;
    StanjeKampanje stanje;
} Kampanja;

typedef struct {
    int id;
    int sifraKanala;
    char naziv[DUZINA_TEKSTA];
    char vrstaMedija[DUZINA_TEKSTA];
    char ciljnaPublika[DUZINA_TEKSTA];
    long cijenaKlika;
    Datum datumPrimjene;
    int dostupan;
} Kanal;

typedef struct {
    int id;
    int kampanjaId;
    int sifraKanala;
    char naslov[DUZINA_TEKSTA];
    Datum pocetak;
    Datum kraj;
    long cijenaKlika;
    long limit;
    StanjeOglasa stanje;
} Oglas;

typedef struct {
    int id;
    int oglasId;
    Datum datum;
    int prikazi;
    int klikovi;
    int kupovine;
    long prihod;
    char napomena[DUZINA_TEKSTA];
} Ucinak;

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

typedef struct {
    ListaKlijenata klijenti;
    ListaKampanja kampanje;
    ListaKanala kanali;
    ListaOglasa oglasi;
    ListaUcinaka ucinci;
    int imaIzmjena;
} Podaci;

#endif
