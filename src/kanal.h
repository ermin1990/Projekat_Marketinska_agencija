#ifndef KANAL_H
#define KANAL_H

#include <stddef.h>
#include "zajednicko.h"

/* Obavezni potpisi modula (ne mijenjati zbog spajanja s ostatkom tima) */
void meniKanali(Podaci *podaci);

int ucitajKanale(ListaKanala *lista, const char *putanja);
int sacuvajKanale(ListaKanala *lista, const char *putanja);

Kanal *nadjiCijenu(ListaKanala *lista, int sifraKanala, Datum datum);

/* Upravljanje memorijom i pretraga */
void oslobodiKanale(ListaKanala *lista);
int osigurajKapacitetKanala(ListaKanala *lista, size_t trazeniKapacitet);
Kanal *nadjiKanalPoId(ListaKanala *lista, int id);
int sljedeciIdKanala(const ListaKanala *lista);
int sljedecaSifraKanala(const ListaKanala *lista);

/* Validacije i rad sa Datum strukturom */
int validanDatum(Datum d);
int uporediDatum(Datum a, Datum b);
int postojiCijenaNaDatum(const ListaKanala *lista, int sifraKanala, Datum datum, int izuzmiId);

/* CRUD, historija cijena i dostupnost */
int dodajKanal(Podaci *podaci, const Kanal *noviKanal);
int dodajNovuCijenu(Podaci *podaci, int sifraKanala, Datum datumPrimjene, long cijenaKlika);
int izmijeniKanal(Podaci *podaci, int id, const Kanal *azuriran);
int promijeniDostupnostKanala(Podaci *podaci, int id, int dostupan);
int obrisiKanal(Podaci *podaci, int id, int imaPovezanihOglasa, int imaObracuna);

/* Kalkulator klikova, filtriranje i sortiranje */
void izracunajKlikoveZaBudzet(long budzetFeninga, long cijenaKlikaFeninga,
                                long *brojKlikova, long *ostatakFeninga);
size_t filtrirajKanale(const ListaKanala *lista, const char *ciljnaPublika,
                       int samoDostupni, Kanal **izlazniNiz);
void sortirajKanalePoCijeni(Kanal *niz, size_t broj, int uzlazno);

/* Izvoz filtriranih zapisa (zajednička opcija 7 u glavnom meniju) */
int izveziFiltriraneKanale(const ListaKanala *lista, const char *izlaznaPutanja,
                           const char *ciljnaPublika, int samoDostupni, int sortirajPoCijeni);

#endif
