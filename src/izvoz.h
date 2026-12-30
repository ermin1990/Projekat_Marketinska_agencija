#ifndef IZVOZ_H
#define IZVOZ_H

#include "zajednicko.h"

/* Obavezni ulaz za opciju 7 u glavnom meniju (ne mijenjati potpis) */
void izveziPodatke(Podaci *podaci);

/* Pomoćne funkcije za filtrirani izvoz (TSV / tabulatorom odvojena polja) */
int izveziKanaleUFajl(const Podaci *podaci, const char *putanja,
                      const char *ciljnaPublika, int samoDostupni,
                      int sortirajPoCijeni);

int izveziOglaseUFajl(const Podaci *podaci, const char *putanja,
                      int kampanjaId, int sifraKanala, int samoAktivni);

int izveziUcinakUFajl(const Podaci *podaci, const char *putanja,
                      int oglasId, Datum odDatuma, Datum doDatuma);

int izveziZbirniPregledUFajl(const Podaci *podaci, const char *putanja);

#endif
