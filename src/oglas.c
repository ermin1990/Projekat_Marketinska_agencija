#include "oglas.h"
#include "provjera.h"
#include "ucinak.h"
#include "unos.h"
#include "kampanja.h"
#include "datoteke.h"

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include <time.h>

//pretraga ad po id
Oglas *nadjiOglas(ListaOglasa *lista, int id){
    ListaOglasa oglasi = *lista;
    for(size_t i=0; i<oglasi.broj; i++){
        if(oglasi.niz[i].id==id){
            return &oglasi.niz[i];
        }
    }


    return NULL;
}
//sabiranje limita og
static long saberiLimite(ListaOglasa lista, int kampanjaId, int preskociId){

    long zbir=0;
    for(size_t i=0; i<lista.broj; i++){
        Oglas oglas=lista.niz[i];

        if(oglas.kampanjaId != kampanjaId){
            continue;
        }
        if(oglas.stanje == OGLAS_OTKAZAN){
            continue;
        }
        if(oglas.id == preskociId){
            continue;
        }
        if(oglas.limit> LONG_MAX - zbir){
            return -1;
        }
        zbir= zbir+oglas.limit;
    }
    return zbir;
}
//ukupno limit ad 1 kampanje
long zbirLimita(ListaOglasa *lista, int kampanjaId){
    return saberiLimite(*lista, kampanjaId, 0);
}
//pretraga po id
static Kampanja *kampanja(Podaci *podaci, int id){
   return nadjiKampanju(&(*podaci).kampanje, id);
}
//pronalazk cijene klik
long kgCijena(Podaci *podaci, int sifra, Datum pocetak, int ponuda) {
    ListaKanala kanali = (*podaci).kanali;
    int datumOglasa = kgDatum(pocetak);
    int datumCijene = 0;
    int zadnjiDatum = 0;
    int dostupanTada = 0;
    int dostupanSada = 0;
    long cijena = 0;

    for (size_t i = 0; i < kanali.broj; i++) {
        Kanal kanal = kanali.niz[i];
        if (kanal.sifraKanala != sifra) {
            continue;
        }
        int datum = kgDatum(kanal.datumPrimjene);
        if (datum > zadnjiDatum) {
            zadnjiDatum = datum;
            dostupanSada = kanal.dostupan;
        }
        if (datum <= datumOglasa && datum > datumCijene) {
            datumCijene = datum;
            cijena = kanal.cijenaKlika;
            dostupanTada = kanal.dostupan;
        }
    }

    //dostupnost kanala
    if (ponuda == 1 && (dostupanTada == 0 || dostupanSada == 0)) {
        return 0;
    }
    return cijena;
}
//pronalazk prvog ucimka kanala
static Ucinak *prviUcinak(Podaci *podaci, int id) {
    ListaUcinaka ucinci = (*podaci).ucinci;
    for (size_t i = 0; i < ucinci.broj; i++) {
        if (ucinci.niz[i].oglasId == id) {
            return &ucinci.niz[i];
        }
    }
    return NULL;
}
//zajednicko funkcija trosak
#if !defined(TIMSKI_TROSAK) && defined(__APPLE__) && defined(__clang__)

extern ProvjeraTroska provjeriTrosak(Podaci *, int, Datum, int)__attribute__((weak_import));

#define KG_OPCIONI_TROSAK

#elif !defined(TIMSKI_TROSAK) && defined(__ELF__) && (defined(__GNUC__) || defined(__clang__))

#pragma weak provjeriTrosak
#define KG_OPCIONI_TROSAK

#endif

//potrisnja oglasa
static long potrosnja(Podaci *podaci, Oglas oglas){
    Ucinak *ucinak=prviUcinak(podaci, oglas.id);

    if(ucinak == NULL){
        return 0;
    }
    #if defined(TIMSKI_TROSAK) || defined(KG_OPCIONI_TROSAK)

    #ifdef KG_OPCIONI_TROSAK
    if(provjeriTrosak !=NULL)
    #endif
    {
        ProvjeraTroska t=provjeriTrosak(podaci, oglas.id, (*ucinak).datum, (*ucinak).klikovi);
        if(!t.oglasPostoji || t.noviUkupniTrosak<0) return -1;

        return t.noviUkupniTrosak;
    }
    #endif
#ifndef TIMSKI_TROSAK
    //obracun potrosnje
    long zbir = 0;
    for (size_t i = 0; i < (*podaci).ucinci.broj; i++) {
        Ucinak dnevni = (*podaci).ucinci.niz[i];
        if (dnevni.oglasId != oglas.id) {
            continue;
        }
        if (dnevni.klikovi > (LONG_MAX - zbir) / oglas.cijenaKlika) {
            return -1;
        }
        zbir += dnevni.klikovi * oglas.cijenaKlika;
    }
    return zbir;
#endif
}
//iznos u km
static void ispisiKM(long feninzi) {
    printf("%ld,%02ld KM", feninzi / 100, feninzi % 100);
}
//razlog odbija
static int odbij(const char *razlog) {
    puts(razlog);
    return 0;
}

//provjera preklapanja termina
static int istiTermin(Oglas prvi, Oglas drugi){
    if(prvi.id==drugi.id || drugi.stanje ==OGLAS_OTKAZAN){
        return 0;
    }
    if(prvi.kampanjaId != drugi.kampanjaId){
        return 0;
    }
    if(prvi.sifraKanala != drugi.sifraKanala){
        return 0;
    }
    if(strcmp(prvi.naslov, drugi.naslov)!=0){
        return 0;
    }
    if(kgDatum(prvi.kraj)<kgDatum(drugi.pocetak)){
        return 0;
    }
    if(kgDatum(drugi.kraj)<kgDatum(prvi.pocetak)){
        return 0;
    }
    return 1;
}
//raspolozivi budzet kompanj
static int imaNovca(ListaOglasa lista, Oglas oglas, long budzet) {
    long zauzeto = saberiLimite(lista, oglas.kampanjaId, oglas.id);
    if (zauzeto < 0 || zauzeto > budzet) {
        return odbij("Ostali limiti prelaze budzet.");
    }
    long slobodno = budzet - zauzeto;
    if (oglas.limit <= slobodno) {
        return 1;
    }

    printf("Rasporedjeno ");
    ispisiKM(zauzeto);
    printf(" + ");
    ispisiKM(oglas.limit);
    if (oglas.limit <= LONG_MAX - zauzeto) {
        printf(" = ");
        ispisiKM(zauzeto + oglas.limit);
    }
    printf(" | Budzet ");
    ispisiKM(budzet);
    printf(" | Prekoracenje ");
    ispisiKM(oglas.limit - slobodno);
    return odbij(". Odbijeno.");
}
//ispravnost oglasa
int kgPravila(Podaci *podaci, Oglas oglas){
    Kampanja *odabranaKampanja =kampanja(podaci, oglas.kampanjaId);

//provjera postojanja kampanje
   if (odabranaKampanja == NULL) {
        return odbij("Kampanja ne postoji.");
    }
    //provjera naslova id i stanja
    if (!kgTekst(oglas.naslov) || oglas.id <= 0 ||
        oglas.stanje < OGLAS_PLANIRAN || oglas.stanje > OGLAS_OTKAZAN) {
        return odbij("Neispravan naslov, oznaka ili stanje oglasa.");
    }
    //novcane iznosi
    if (oglas.cijenaKlika <= 0 || oglas.limit < 0) {
        return odbij("Pogresan iznos.");
    }
    Kampanja izabrana = *odabranaKampanja;
    int od = kgDatum(oglas.pocetak);
    int doDana = kgDatum(oglas.kraj);


    //prov datuma
    if (!kgDan(od) || !kgDan(doDana)) return odbij("Datum ne postoji.");
    if (od > doDana || od < kgDatum(izabrana.pocetak) || doDana > kgDatum(izabrana.kraj)) {
        return odbij("Period mora biti unutar kampanje.");
    }

    // prov kanala i cijene
    if (kgCijena(podaci, oglas.sifraKanala, oglas.pocetak, 0) == 0) {
        return odbij("Kanal ili cijena ne postoji.");
    }
    //provjera stanja oglasa
    if (oglas.stanje == OGLAS_OTKAZAN) {
        if (prviUcinak(podaci, oglas.id) != NULL) {
            return odbij("Otkazani oglas ne smije imati ucinak.");
        }
        return 1;
    }
    if (oglas.stanje != OGLAS_ZAVRSEN && izabrana.stanje == KAMPANJA_ZAVRSENA) {
        return odbij("Kampanja je zavrsena.");
    }
    if (oglas.stanje == OGLAS_AKTIVAN && izabrana.stanje != KAMPANJA_AKTIVNA) {
        return odbij("Kampanja nije aktivna.");
    }
//provjera preklapanja termina
    for (size_t i = 0; i < (*podaci).oglasi.broj; i++) {
        if (istiTermin(oglas, (*podaci).oglasi.niz[i])) {
            return odbij("Preklapanje termina za istu kampanju, kanal i naslov.");
        }
    }
    //provjera budzeta
    if (imaNovca((*podaci).oglasi, oglas, izabrana.budzet) == 0) {
        return 0;
    }
//provjera ucinka
    for (size_t i = 0; i < (*podaci).ucinci.broj; i++) {
        Ucinak dnevni = (*podaci).ucinci.niz[i];
        int datum = kgDatum(dnevni.datum);
        if (dnevni.oglasId == oglas.id && (datum < od || datum > doDana)) {
            return odbij("Izmjena bi izostavila postojeci ucinak.");
        }
    }
    //provjera potrosnje
    long trosak = potrosnja(podaci, oglas);
    if (trosak < 0 || oglas.limit < trosak) {
        return odbij("Limit je ispod potrosnje ili je trosak neispravan.");
    }
    //provjera stanja oglasa
    if (oglas.stanje == OGLAS_ZAVRSEN) {
if(oglas.limit != trosak || prviUcinak(podaci, oglas.id)==NULL){
    return odbij("Za zakljucenje su potrebni rezultati i limiz jednak trosku");
}
    }
    if(oglas.stanje !=OGLAS_ZAVRSEN && !oglas.limit){
        return odbij("Unesi pozitivan limit");
    }
    return 1;
}
//prikaz pojedinacnog oglasa
static void prikazi(Oglas oglas) {
    const char *stanja[] = {"planiran", "aktivan", "zavrsen", "otkazan"};
    printf("#%d | %s | kampanja %d | kanal %d | ", oglas.id, oglas.naslov, oglas.kampanjaId, oglas.sifraKanala);
    ispisiDatum(oglas.pocetak);
    printf(" - ");
    ispisiDatum(oglas.kraj);
    printf(" | klik ");
    ispisiKM(oglas.cijenaKlika);
    printf(" | limit ");
    ispisiKM(oglas.limit);
    /*racuna koliko se klikova moze platiti iz limita oglasa
if (oglas.cijenaKlika > 0) {
    printf(" | Maksimalno klikova: %ld",
           oglas.limit / oglas.cijenaKlika);
}
*/
    printf(" | %s\n", stanja[oglas.stanje]);
}
//odredivanje redoslijed aoglasa
static int trebaZamijeniti(Oglas prvi, Oglas drugiOglas) {
    if (kgDatum(prvi.pocetak) != kgDatum(drugiOglas.pocetak)) {
        return kgDatum(prvi.pocetak) > kgDatum(drugiOglas.pocetak); // zamjena < mjenjanje redoslijeda datuma od najnovijeg prema najstarijem
    }
    if (prvi.sifraKanala != drugiOglas.sifraKanala) {
        return prvi.sifraKanala > drugiOglas.sifraKanala;
    }
    return prvi.id > drugiOglas.id;
}//pregled sortiranje oglasa
static void pregled(Podaci *podaci, int kanal, int sortiraj) {
    ListaOglasa oglasi = (*podaci).oglasi;
    ListaOglasa kopija = {0};
    //oglas po kanalu
    for (size_t i = 0; i < oglasi.broj; i++) {
        Oglas oglas = oglasi.niz[i];
        if (kanal && oglas.sifraKanala != kanal) {
            continue;
        }
        //dodavanje oglasa u privr listu
        if (!kgDodaj(&kopija, oglas)) {
            puts("Nema memorije.");
            free(kopija.niz);
            return;
        }
    }
    //bubble sort
    if (sortiraj) {
        for (size_t i = 0; i < kopija.broj; i++) {
            for (size_t j = 0; j + 1 < kopija.broj - i; j++) {
                if (trebaZamijeniti(kopija.niz[j], kopija.niz[j + 1])) {
                    Oglas pomocni = kopija.niz[j];
                    kopija.niz[j] = kopija.niz[j + 1];
                    kopija.niz[j + 1] = pomocni;
                }
            }
        }
    }

//provjera prazne liste
if(kopija.broj==0){
    puts("Nema oglasa za prikaz");
}
//odabrani oglasa
for(size_t i=0; i<kopija.broj; i++){
    prikazi(kopija.niz[i]);
}
free(kopija.niz);
}
//prolazi kroz prikazane oglase i broji koliko ih je aktivno
/*
int aktivni=0;

for(size_t i=0; i<kopija.broj; i++){
if(kopija.niz[i].stanje==OGLAS_AKTIVAN){
aktivni++;
}
}
printf("\nUkupno prikazanih: %zu\n", kopija.broj);
printf("Aktivnih oglasa: %d\n", aktivni);
*/
#ifndef TIMSKI_UNOS
//provjera teksta
static int ucitajRed(const char *poruka, char *tekst) {
    while (1) {
        printf("%s > ", poruka);
        if (!fgets(tekst, DUZINA_TEKSTA, stdin)) {
            return 0;
        }
        //provjera predugog unosa
        if (!strchr(tekst, '\n')) {
            int c = getchar();
            if (c != '\n' && c != EOF) {
                while ((c = getchar()) != '\n' && c != EOF) {}
                puts("Predug unos.");
                continue;
            }
        }
        size_t duzina = strcspn(tekst, "\n");
        if (duzina && tekst[duzina - 1] == '\r') duzina--;
        tekst[duzina] = 0;
        if (!strcmp(tekst, "!")) {
            return 0;
        }
        if (kgTekst(tekst)) {
            return 1;
        }
        puts("Ponovite unos bez tabulatora i okolnih razmaka.");
    }
}

static int ucitajBroj(const char *poruka, int min, int max, int *broj) {
    char tekst[DUZINA_TEKSTA];
    long vrijednost;
    while (ucitajRed(poruka, tekst)) {
        if (kgBroj(tekst, min, max, &vrijednost)) {
            *broj = (int)vrijednost;
            return 1;
        }
        printf("Unesite broj od %d do %d.\n", min, max);
    }
    return 0;
}

//uns noca
static int iznos(long *limit){
    char tekst[DUZINA_TEKSTA];

    while(ucitajRed("Limit u KM (501 ili 12,50)", tekst)){
        long marke=0;
        long feninzi=0;
        int i=0;

        while(tekst[i]>='0' && tekst [i]<='9'){
            i++;

        }
        //decimalna provje
        if(tekst[i]==',' || tekst[i]=='.'){
            tekst[i]=0;
            i++;

            //prva dec
            int prva = tekst[i]-'0';
            if(prva<0 || prva>9){
                puts("Unesite jednu ili dvije decimale");
                continue;
            }
            feninzi =prva*10;
            i++;

            //ucitavnje druge dec
            if(tekst[i]>='0' && tekst[i]<='9'){
                feninzi=feninzi+(tekst[i]-'0');
                i++;
            }

        }
        //provjera visk
        if(tekst[i]!=0){
            puts("Unesite jednu ili dvije decimale");
            continue;
        }
        //max iznos
        long najveciIznos=(LONG_MAX-feninzi)/100;

        if(kgBroj(tekst, 0, najveciIznos, &marke)==0){
            puts("Neispravan iznos");
            continue;
        }
        //provjera za 0
        if(marke==0 && feninzi==0){
            puts("Potreban je pozitivan iznos");
            continue;
        }
        //marke u f
        *limit=marke*100+feninzi;

        return 1;
    }
    return 0;
}
//potvrda
static int potvrda(const char *pitanje) {
    char tekst[DUZINA_TEKSTA];
    while (ucitajRed(pitanje, tekst)) {
        if (!strcmp(tekst, "d")) {
            return 1;
        }
        if (!strcmp(tekst, "n")) {
            return 0;
        }
        puts("Odaberite d ili n.");
    }
    return 0;
}
#else
//zajednicka funkcija za unos
static int ucitajRed(const char *poruka, char *tekst) { return unesiTekst(poruka, tekst, DUZINA_TEKSTA); }
static int ucitajBroj(const char *poruka, int min, int max, int *broj) { return unesiBroj(poruka, min, max, broj); }
static int iznos(long *broj) { return unesiIznos("Limit u KM", broj); }
static int potvrda(const char *poruka) { return potvrdi(poruka); }
#endif
//unos dat ddmmggg
static int unesiDan(const char *poruka, Datum *datum){
    char tekst[DUZINA_TEKSTA];
    while(ucitajRed(poruka, tekst)){
        if(!strcmp(tekst, "!")) return 0;
        if(strlen(tekst)!=10 || tekst[2] !='.' || tekst[5] !='.'){
            puts("Unesite datum kao DD.MM.GGGG. ");
            continue;
        }
        int ispravno=1;
        for(int i=0; i<10; i++){
            if(i !=2 && i !=5 && (tekst[i]<'0' || tekst[i]>'9')){
                ispravno=0;
                break;
            }
        }
        tekst[2]=tekst[5]='\0';
        long d, m, g;
        if(ispravno && kgBroj(tekst, 1, 31, &d) && kgBroj(tekst+3, 1, 12, &m) && kgBroj(tekst+6, 1000, 9999, &g) && kgDan(g*10000+m*100+d)){
            Datum uneseni={(int)d, (int)m, (int)g};
            *datum=uneseni;
            return 1;
        }
        puts("Datum ne postoji ili format nije ispravan");
    }
    return 0;
}
//prov buduceg dat
static int buduci(Datum datum) {
    //trenutno vrijeme racunara
    time_t sada = time(NULL);
    struct tm *t = localtime(&sada);
    if (t == NULL) {
        return 0;
    }
    struct tm vrijeme = *t;
    Datum danasnjiDatum;
    //dan datum
    danasnjiDatum.godina = vrijeme.tm_year + 1900;
    danasnjiDatum.mjesec = vrijeme.tm_mon + 1;
    danasnjiDatum.dan = vrijeme.tm_mday;
    int danas = kgDatum(danasnjiDatum);
    //poredenje dan i unesenog dat
    return kgDatum(datum) > danas;
}

static int odaberiKanal(Podaci *podaci, Oglas *oglas, int izuzetiKanal) {
    ListaKanala kanali = (*podaci).kanali;
    puts("Dostupni kanali na datum pocetka");
    int ima = 0;
    for (size_t i = 0; i < kanali.broj; i++) {
        Kanal odabraniKanal = kanali.niz[i];
        int sifra=odabraniKanal.sifraKanala;
        if(sifra==izuzetiKanal){
            continue;
        }
        size_t j=0;
        while(j<i && kanali.niz[j].sifraKanala !=sifra){
            j++;
        }
        if(j<i){
            continue;
        }
        //vazeca cijen aklika
        long cijena=kgCijena(podaci, sifra, (*oglas).pocetak, 1);

        //dostupni kanal i cijena
        if(cijena){
            printf("%d %s | ", sifra, odabraniKanal.naziv);

            ispisiKM(cijena);
            puts("");
            ima=1;
        }
    }
    //provjera dostup kanla
    if(!ima){
        return odbij("Nema dostupnog kanala s vazecom cijenom");
    }
    int izbor;
    //sifre zeljenog kanal
    while(ucitajBroj("Sifra kanala", 1, INT_MAX, &izbor)){
        long cijena=kgCijena(podaci, izbor, (*oglas).pocetak, 1);

        if(izbor!=izuzetiKanal && cijena>0){
            (*oglas).sifraKanala=izbor;
            (*oglas).cijenaKlika=cijena;

            return 1;
        }
        puts("Odaberite drugi dostupan kanal");
    }
    return 0;
}
//potvrda izmjene
static void potvrdiPromjenu(Podaci *podaci, Oglas oglas, const char *radnja, int brisi){
    //pronalazk post oglasa
    Oglas *stari=nadjiOglas(&(*podaci).oglasi, oglas.id);

    //prije promjene
    if(stari !=NULL){
        puts("Prije");
        prikazi(*stari);
    }
    if(!brisi){
        puts("Prijedlog");
        prikazi(oglas);

        if(!kgTekst(oglas.naslov)||!kgPravila(podaci, oglas)){
            return;
        }
    }
    //potvrda bris
    if(brisi==1){
        if(!potvrda("Obrisati (d/n)")){
            return;
        }
    }else {
        //spremanje
        if(!potvrda("Sacuvati (d/n)")){
            return;
        }
    }
    if((*podaci).imaIzmjena){
        if(!potvrda("Prvo sacuvati sve zajednicke izmjene (d/n)")) return;
        if(!sacuvajSve(podaci)){
            puts("Zajednicko spremanje nije uspjelo");
            return;
        }
    }
    if(kgPotvrdi(&(*podaci).oglasi, oglas, radnja, brisi)){
        puts("Spremljeno");
    }else{
        puts("Spremanje nije uspjelo. Lista nije promjenjena");
    }
    
}
//dod oglasa
static void dodajOglas(Podaci *podaci, Oglas *izvor) {
    Oglas oglas = {0};
    //dodavanje id
    oglas.id = kgId(&(*podaci).oglasi);
    if (!oglas.id) {
        puts("Nema nove oznake. Provjerite historiju.");
        return;
    }
    //kop postojeceg oglas
    if (izvor != NULL) {
        Oglas original = *izvor;
        oglas.kampanjaId = original.kampanjaId;
        oglas.pocetak = original.pocetak;
        oglas.kraj = original.kraj;
        oglas.limit = original.limit;
        strcpy(oglas.naslov, original.naslov);
    } else {
        //prikas akt kampanja
        for (size_t i = 0; i < (*podaci).kampanje.broj; i++) {
            Kampanja odabranaKampanja = (*podaci).kampanje.niz[i];
            //neakt kampanja
            if (odabranaKampanja.stanje != KAMPANJA_AKTIVNA) {
                continue;
            }
            //podaci kampanje
            printf("%d %s | ", odabranaKampanja.id, odabranaKampanja.naziv);
            ispisiDatum(odabranaKampanja.pocetak);
            printf(" - ");
            ispisiDatum(odabranaKampanja.kraj);
            printf(" | slobodno ");
            //preostali budzet
            ispisiKM(odabranaKampanja.budzet - zbirLimita(&(*podaci).oglasi, odabranaKampanja.id));
            puts("");
        }
        if (!ucitajBroj("ID aktivne kampanje", 1, INT_MAX, &oglas.kampanjaId)) {
            return;
        }
    }
    Kampanja *odabranaKampanja = kampanja(podaci, oglas.kampanjaId);
    if (odabranaKampanja == NULL || (*odabranaKampanja).stanje != KAMPANJA_AKTIVNA) {
        puts("Potrebna je aktivna kampanja.");
        return;
    }
    //unos za novi oglas
    if (izvor == NULL) {
        if (!ucitajRed("Naslov", oglas.naslov)) {
            return;
        }
        if (!unesiDan("Pocetak DD.MM.GGGG", &oglas.pocetak) || !unesiDan("Kraj DD.MM.GGGG", &oglas.kraj)) {
            return;
        }
    }
int izvorniKanal=0;
if(izvor !=NULL){
    izvorniKanal=(*izvor).sifraKanala;
}
//oabir dostupnog kanala
if(!odaberiKanal(podaci, &oglas, izvorniKanal)){
    return;
}
//limit za nov oglas
if(izvor==NULL && !iznos(&oglas.limit)){
    return;
}
//stanje oglasa
int stanje;
if(!ucitajBroj("0 planiran | 1 aktivan", 0, 1, &stanje)){
    return;

}
oglas.stanje=(StanjeOglasa)stanje;
//dodavanje i kop oglasa
if(izvor==NULL){
    potvrdiPromjenu(podaci, oglas, "DODAJ", 0);
}else{
    potvrdiPromjenu(podaci, oglas, "KOPIJA", 0);
}
}
static void izmijeni(Podaci *podaci, Oglas oglas) {
    //odabir podatka za izmjenu
    int polje;
    if (!ucitajBroj("1 naslov | 2 limit | 3 kraj | 4 pocetak | 5 kanal | 6 aktiviraj", 1, 6, &polje)) {
        return;
    }
    if ((polje == 4 || polje == 5) && prviUcinak(podaci, oglas.id)) {
        puts("Ucinak zakljucava kanal, pocetak i cijenu.");
        return;
    }
    switch (polje) {
        //izmjena naslova
        case 1:
            if (!ucitajRed("Novi naslov", oglas.naslov)) {
                return;
            }
            break;
            //izmjena limita
        case 2:
            if (!iznos(&oglas.limit)) {
                return;
            }
            break;
            //izmjena zavrsnog datuma
        case 3:
            if (!unesiDan("Novi kraj DD.MM.GGGG", &oglas.kraj)) {
                return;
            }
            break;
            //izmjena pocetnog datuma
        case 4:
            if (!buduci(oglas.pocetak)) {
                puts("Samo buduci oglas se moze premjestiti.");
                return;
            }
            //novi pocetni datum
            if(!unesiDan("Novi pocetak DD.MM.GGGG", &oglas.pocetak)){
                return;
            }
            //provjera datum u buduc
            if(!buduci(oglas.pocetak)){
                puts("Odaberite buduci datum");
                return;
            }
            //cijena za novi datum
            oglas.cijenaKlika=kgCijena(podaci, oglas.sifraKanala, oglas.pocetak, 1);
            //dostup cijena
            if(!oglas.cijenaKlika){
                puts("Nema dostupne cijene");
                return;
            }
            //prikaz potvrde cijena
            printf("Nova cijena ");
            ispisiKM(oglas.cijenaKlika);

            if(!potvrda(" | Prihvati cijenu (d/n)")){
                return;
            }
            break;
            //promjena kanla
            case 5:
            if(!odaberiKanal(podaci, &oglas, oglas.sifraKanala)){
                return;
            }
            break;
            //aktiviranje oglasa
            case 6:
            oglas.stanje=OGLAS_AKTIVAN;
            break;
        }
        potvrdiPromjenu(podaci, oglas, "IZMJENA", 0);
    }
static void radnjaPoId(Podaci *podaci, int broj) {
    //unos id oglas
    int id;
    if (!ucitajBroj("ID oglasa", 1, INT_MAX, &id)) {
        return;
    }
    //pretraga po id
    Oglas *oglas = nadjiOglas(&(*podaci).oglasi, id);
    if (oglas == NULL) {
        puts("Oglas nije pronadjen.");
        return;
    }
    prikazi(*oglas);
    //ukupna potrosnja oglasa
    if (broj == 3) {
        printf("Potroseno ");
        ispisiKM(potrosnja(podaci, *oglas));
        puts("");
        //koristenje ppotrosnje za racunanje preostale kolicine novca i iskoristenig limita
        /*
        long trosak = potrosnja(podaci, *oglas);

    if(trosak >= 0 && trosak <= (*oglas).limit
       && (*oglas).limit > 0){

        printf("Preostalo: ");
        ispisiKM((*oglas).limit - trosak);

        printf("\nIskoristeno: %.2f%%\n",
               100.0 * trosak / (*oglas).limit);
    }
        */
        return;
    }
    if (broj == 8) {
        dodajOglas(podaci, oglas);
        return;
    }
    if ((*oglas).stanje == OGLAS_ZAVRSEN || (*oglas).stanje == OGLAS_OTKAZAN) {
        puts("Zakljucana historija. Dozvoljeni su pregled i kopiranje.");
        return;
    }
    //izmjena oglasa
    if(broj==4){
        izmijeni(podaci, *oglas);
        return;
    }
    //dnevni ucinak oglasa
    Ucinak *ucinak=prviUcinak(podaci, id);

    //brisanje koji nema ucniak
    if(broj==5 && !ucinak){
        potvrdiPromjenu(podaci, *oglas, "BRISANJE", 1);
        return;
    }
if(broj==5){
    printf("Ucinak #%d sprecava brisanje\n ", (*ucinak).id);
    if(!potvrda("Ponuditi zakljucenje (d/n)")){
        return;
    }
}
Oglas izmjena=*oglas;
if(ucinak!=NULL){
    izmjena.stanje=OGLAS_ZAVRSEN;
    izmjena.limit=potrosnja(podaci, izmjena);
    if(izmjena.limit<0){
        puts("Nije moguce utvrditi potrosnju");
        return;
    }
    potvrdiPromjenu(podaci, izmjena, "ZAKLJUCENJE", 0);
}else{
    izmjena.stanje=OGLAS_OTKAZAN;
    potvrdiPromjenu(podaci, izmjena, "OTKAZIVANJE", 0);
}
}
static void podmeni(Podaci *podaci) {
    int broj, kanal;
    while (1) {
        puts("\nOGLASI | ! odustani | 0 nazad\n1 Dodaj   2 Svi   3 Nadji po ID   4 Izmijeni   5 Obrisi");
        puts("6 Filter po kanalu   7 Sortiraj po datumu i kanalu   8 Kopiraj   9 Otkazi ili zakljuci");
        if (!ucitajBroj("Izbor", 0, 9, &broj) || broj == 0) {
            return;
        }
        switch (broj) {
            //dodavanje oglasa
            case 1: 
            dodajOglas(podaci, NULL); 
            break;
            //prikaz svih oklasa
            case 2: 
            pregled(podaci, 0, 0); 
            break;

            case 6:
                if (ucitajBroj("Sifra kanala", 1, INT_MAX, &kanal)) {
                    pregled(podaci, kanal, 1);
                }
                break;
                //sortiranje prema datumu
            case 7: 
            pregled(podaci, 0, 1); 
            break;
            default: 
            radnjaPoId(podaci, broj);
        }
    }
}
void meniOglasi(Podaci *podaci){
    if(kgProvjeri(podaci)){
        podmeni(podaci);
    }
}
