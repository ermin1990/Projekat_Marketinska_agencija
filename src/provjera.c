#include "provjera.h"
#include "oglas.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <stdint.h>
#include <errno.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif
static const char *put[]={
    "podaci/klijent.txt",
    "podaci/kampanja.txt",
    "podaci/kanal.txt",
    "podaci/oglas.txt",
    "podaci/ucinak.txt",
    "podaci/oglas_historija.txt"
};

static const char *naslov[]={

    //klijenti
    "id\tsifraKlijenta\tnaziv\tkontakt\tdjelatnost\t"
    "brojUgovora\tpocetakDan\tpocetakMjesec\tpocetakGodina\tkrajDan\tkrajMjesec\tkrajGodina\tvrijednost\tstanje",

    //kampanje
    "id\tugovorId\tnaziv\tcilj\tpocetakDan\tpocetakMjesec\tpocetakGodina\tkrajDan\tkrajMjesec\tkrajGodina\tbudzet\tstanje",

    //kanali
    "id\tsifraKanala\tnaziv\tvrstaMedija\tciljnaPublika\t"
    "cijenaKlika\tdatumDan\tdatumMjesec\tdatumGodina\tdostupan",

    //oglasi
    "id\tkampanjaId\tsifraKanala\tnaslov\tpocetakDan\tpocetakMjesec\tpocetakGodina\tkrajDan\tkrajMjesec\tkrajGodina\t"
    "cijenaKlika\tlimit\tstanje",

    //dnevni ucinak
    "id\toglasId\tdatumDan\tdatumMjesec\tdatumGodina\tprikazi\tklikovi\tkupovine\tprihod\tnapomena",

    //historija oglasa
    "radnja\tid\tkampanjaId\tsifraKanala\tnaslov\tpocetak\t"
    "kraj\tcijenaKlika\tlimit\tstanje"

};
//pro za br
int kgBroj(const char *s, long min, long max, long *rez){
    char *kraj;
    errno=0;
    long n=strtol(s, &kraj, 10);
    if(errno || kraj==s || *kraj || n<min || n>max) return 0;
    *rez=n;
    return 1;

}
//pro za txt
int kgTekst(const char *s){
    size_t n=strlen(s);
    if(!n || n>=DUZINA_TEKSTA) return 0;
    if(isspace((unsigned char)s[0])|| isspace((unsigned char)s[n-1])) return 0;
    for(size_t i=0; i<n; i++){
        if(iscntrl((unsigned char)s[i])) return 0;
    }
        return 1;


}
//cijeli br
int kgDatum(Datum d){
    return d.godina*10000+d.mjesec*100+d.dan;
}

// u datum br
static Datum datum(long n){
    Datum d={n%100, n/100%100, n/10000};
    return d;

}
//provjera dat
int kgDan(long n){
    if(n<10000101 || n>99991231) return 0;
    Datum d=datum(n);
    int g=d.godina;
    //mjes i presupno za feb
    int dani[]={0,31,28,31,30,31,30,31,31,30,31,30,31};
    if(g%400==0 || (g%100!=0 && g%4==0)) dani[2]++;
    return d.mjesec >=1 && d.mjesec<=12 && d.dan>=1 && d.dan<=dani[d.mjesec];

}
//memor
void kgOslobodi(Podaci *p){
    free((*p).klijenti.niz);
    free((*p).kampanje.niz);
    free((*p).kanali.niz);
    free((*p).oglasi.niz);
    free((*p).ucinci.niz);

    *p=(Podaci){0};
}
//rezervacija memorije
static void*prostor(void *niz, size_t broj, size_t *kapacitet, size_t velicina){
    if(broj<*kapacitet){
        return niz;
    }
    size_t noviKapacitet=2;
    if(*kapacitet>0){
        if(*kapacitet > SIZE_MAX/2){
            return NULL;
        }
        noviKapacitet=(*kapacitet)*2;

    }
    if(noviKapacitet > SIZE_MAX/velicina){
        return NULL;
    }
    size_t bajtovi=noviKapacitet*velicina;
    void*privremeni;
    if(niz==NULL){
        privremeni=malloc(bajtovi);
    }else{
        privremeni=realloc(niz, bajtovi);

    }
    if(privremeni==NULL){
        return NULL;
    }
    *kapacitet=noviKapacitet;
    return privremeni;
}

//dodavanje u dinamicki niz oglas
int kgDodaj(ListaOglasa *lista, Oglas oglas){
    size_t broj=(*lista).broj;
    Oglas*novi=prostor((*lista).niz, broj, &(*lista).kapacitet, sizeof(Oglas));
    if(novi==NULL){
        return 0;
    }
    (*lista).niz=novi;
    novi[broj]=oglas;
    (*lista).broj++;
    return 1;

    }
//pojedinacna polja
static int podijeliRed(char *red, char *polje[], int ocekivano){
    int broj=1;
    polje[0]=red;
    for(int i=0; red[i]!=0; i++){
        if(red[i]=='\t'){
            if(broj==ocekivano){
                return 0;
            }
            red[i]=0;
            polje[broj]=&red[i+1];
            broj++;
        }

    }
    if(broj!=ocekivano){
        return 0;
    }
    for(int i=0; i<broj; i++){
        if(kgTekst(polje[i])==0){
            return 0;
        }
    }
    return 1;
}
//tekst u datum i prov
static int datumIzTeksta(char *tekst, long *broj){
    if(strlen(tekst)!=8) return 0;
    if(!kgBroj(tekst, 10000101, 99991231, broj)) return 0;
    return kgDan(*broj);

}
//prov polja dat
static int polja(char *red, int tip, char *tekst[], long broj[]){
int brojKolona[]={10, 8, 8, 9, 8};
if(!podijeliRed(red, tekst, brojKolona[tip])) return 0;

if(!kgBroj(tekst[0], 1, INT_MAX, &broj[0])) return 0;
if(!kgBroj(tekst[1], 1, INT_MAX, &broj[1])) return 0;

switch(tip){
    //ug
    case 0:
        if(!datumIzTeksta(tekst[6], &broj[6])) return 0;
        if(!datumIzTeksta(tekst[7], &broj[7])) return 0;
        if(!kgBroj(tekst[8], 0, LONG_MAX, &broj[8])) return 0;
        if(!kgBroj(tekst[9], 0, 1, &broj[9])) return 0;
        break;

        //kamp
    case 1:
        if(!datumIzTeksta(tekst[4], &broj[4])) return 0;
        if(!datumIzTeksta(tekst[5], &broj[5])) return 0;
        if(!kgBroj(tekst[6], 0, LONG_MAX, &broj[6])) return 0;
        if(!kgBroj(tekst[7], 0, 2, &broj[7])) return 0;
        break;

        //pare
    case 2:
    if(!kgBroj(tekst[5], 1, LONG_MAX, &broj[5])) return 0;
    if(!datumIzTeksta(tekst[6], &broj[6])) return 0;
    if(!kgBroj(tekst[7], 0, 1, &broj[7])) return 0;
    break;

    //ad
    case 3:
    if(!kgBroj(tekst[2], 1, INT_MAX, &broj[2])) return 0;
    if(!datumIzTeksta(tekst[4], &broj[4])) return 0;
    if(!datumIzTeksta(tekst[5], &broj[5])) return 0;
    if(!kgBroj(tekst[6], 1, LONG_MAX, &broj[6])) return 0;
    if(!kgBroj(tekst[7], 0, LONG_MAX, &broj[7])) return 0;
    if(!kgBroj(tekst[8], 0, 3, &broj[8])) return 0;
    break;
// ucinak
case 4:
if(!datumIzTeksta(tekst[2], &broj[2])) return 0;
for(int i=3; i<=5; i++){
    if(!kgBroj(tekst[i], 0, INT_MAX, &broj[i])) return 0;
}
if(!kgBroj(tekst[6], 0, LONG_MAX, &broj[6])) return 0;
break;
}
return 1;
}
//zap iz dat
static int zapis(Podaci *podaci, int tip, char *red, int *zadnji){
    char *tekst[10];
    long broj[10]={0};
    //historija
    if(tip==5){
        char *tab=strchr(red, '\t');
        if(!tab) return 0;
        *tab=0;

        //test radnji
        if(strcmp(red, "DODAJ")&&
        strcmp(red, "KOPIJA")&&
        strcmp(red, "PRIJE")&&
        strcmp(red, "IZMJENA")&&
        strcmp(red, "BRISANJE")&&
        strcmp(red, "OTKAZIVANJE")&&
        strcmp(red, "ZAKLJUCENJE"))
        return 0;

        if(!polja(tab+1, 3, tekst, broj)|| broj[8]>3 || broj[4]>broj[5]) return 0;
        if(broj[0]> *zadnji) *zadnji=(int)broj[0];
        return 1;
    }
    if(!polja(red, tip, tekst, broj)) return 0;
    //klijemt i ug

    if(tip==0){
        if(broj[9]>1 || broj[6]>broj[7]) return 0;
        ListaKlijenata lista=(*podaci).klijenti;
        Klijent *novi=prostor(lista.niz, lista.broj, &lista.kapacitet, sizeof(Klijent));
        if(!novi) return 0;
        lista.niz=novi;
        Klijent u={broj[0], broj[1], "", "", "", "", datum(broj[6]), datum(broj[7]), broj[8], broj[9]};
        strcpy(u.naziv, tekst[2]);
        strcpy(u.kontakt, tekst[3]);
    

strcpy(u.djelatnost, tekst[4]);
        strcpy(u.brojUgovora, tekst[5]);
        novi[lista.broj] = u;
        lista.broj++;
        (*podaci).klijenti = lista;
        //kampanje
    } else if (tip == 1) {
        if (broj[7] > 2 || broj[4] > broj[5]) return 0;
        ListaKampanja lista = (*podaci).kampanje;
        Kampanja *novi = prostor(lista.niz, lista.broj, &lista.kapacitet, sizeof(Kampanja));
        if (!novi) return 0;
        lista.niz = novi;
        Kampanja k = {broj[0], broj[1], "", "", datum(broj[4]), datum(broj[5]), broj[6], broj[7]};
        strcpy(k.naziv, tekst[2]);
        strcpy(k.cilj, tekst[3]);
        novi[lista.broj] = k;
        lista.broj++;
        (*podaci).kampanje = lista;
        //kanali i cijene
    } else if (tip == 2) {
        if (broj[7] > 1) return 0;
        ListaKanala lista = (*podaci).kanali;
        Kanal *novi = prostor(lista.niz, lista.broj, &lista.kapacitet, sizeof(Kanal));
        if (!novi) return 0;
        lista.niz = novi;
        Kanal k = {broj[0], broj[1], "", "", "", broj[5], datum(broj[6]), broj[7]};
        strcpy(k.naziv, tekst[2]);
        strcpy(k.vrstaMedija, tekst[3]);
        strcpy(k.ciljnaPublika, tekst[4]);
        novi[lista.broj] = k;
        lista.broj++;
        (*podaci).kanali = lista;
        //oglasi
    } else if (tip == 3) {
        if (broj[8] > 3 || broj[4] > broj[5]) return 0;
        Oglas o = {broj[0], broj[1], broj[2], "", datum(broj[4]), datum(broj[5]), broj[6], broj[7], broj[8]};
        strcpy(o.naslov, tekst[3]);
        return kgDodaj(&(*podaci).oglasi, o);
        //dnevni ucinak
    } else {
        if (broj[5] > broj[4] || broj[4] > broj[3]) return 0;
        ListaUcinaka lista = (*podaci).ucinci;
        Ucinak *novi = prostor(lista.niz, lista.broj, &lista.kapacitet, sizeof(Ucinak));
        if (!novi) return 0;
        lista.niz = novi;
        Ucinak u = {broj[0], broj[1], datum(broj[2]), broj[3], broj[4], broj[5], broj[6], ""};
        strcpy(u.napomena, tekst[7]);
        novi[lista.broj] = u;
        lista.broj++;
        (*podaci).ucinci = lista;
    }
    return 1;
}
//citanje datoteke
//Tri kolone datuma pretvaramo u interni GGGGMMDD
static int normalizuj(char *red, int tip) {
    char *polje[14];
    char kopija[1024];
    int n = 1;
    int kolone[] = {14, 12, 10, 13, 10};
    int prviDatum[] = {6, 4, 6, 4, 2};
    int drugiDatum[] = {9, 7, -1, 7, -1};

    strcpy(kopija, red);
    polje[0] = kopija;

    for (size_t i = 0; kopija[i]; i++) {
        if (kopija[i] == '\t') {
            if (n == kolone[tip]) return 0;
            kopija[i] = '\0';
            polje[n++] = &kopija[i + 1];
        }
    }

    if (n != kolone[tip]) return 0;

    size_t duzina = 0;
    red[0] = '\0';

    for (int i = 0; i < n; i++) {
        int upis;

        if (i == prviDatum[tip] || i == drugiDatum[tip]) {
            long d, m, g;

            if (!kgBroj(polje[i], 1, 31, &d) ||
                !kgBroj(polje[i+1], 1, 12, &m) ||
                !kgBroj(polje[i+2], 1000, 9999, &g)) return 0;

            long datumBroj = g * 10000 + m * 100 + d;

            if (!kgDan(datumBroj)) return 0;

            upis = snprintf(red+duzina, 1024-duzina, "%s%08ld",
                            i ? "\t" : "", datumBroj);

            i += 2;
        } else {
            const char *tekst = polje[i];

            if (tip == 4 && i == n-1 && !*tekst) tekst = "-";

            upis = snprintf(red+duzina, 1024-duzina, "%s%s",
                            i ? "\t" : "", tekst);
        }

        if (upis < 0 || (size_t)upis >= 1024-duzina) return 0;

        duzina += (size_t)upis;
    }

    return 1;
}
static int citaj(Podaci *p, int tip, const char *ime, int *zadnji) {
    FILE *f = fopen(ime, "r");
    if (!f) {
        perror(ime);
        return 0;
    }
char red[1024];
size_t br=0;
int ok=1;

//po redu
while(fgets(red, sizeof red, f)){
    br++;
    if(!strchr(red, '\n')&& !feof(f)) break;
    red[strcspn(red, "\n")]=0;
    size_t n=strlen(red);
    if(n && red[n-1]=='\r') red[n-1]=0;
    if(br==1)ok=strcmp(red, naslov[tip])==0;
    else ok=(tip==5 || normalizuj(red, tip)) && zapis(p, tip, red, zadnji);
    if(!ok)break;
}
if(ferror(f)||!feof(f)||br==0)ok=0;
if(fclose(f))ok=0;
if(br==0)br=1;
if(!ok) printf("%s red %zu: ostecen zapis, zaglavlje ili nedovoljno memorije\n", ime, br);
return ok;
}
int ucitajOglase(ListaOglasa *lista, const char *putanja){
    FILE *f=fopen(putanja, "r");
    if(!f) return errno == ENOENT && (*lista).broj ==0;
    if(fclose(f)) return 0;
    Podaci p={0};
    if(!citaj(&p, 3, putanja, NULL)){
        free(p.oglasi.niz);
        return 0;
    }
    for(size_t i=0; i<p.oglasi.broj; i++){
        if(nadjiOglas(&p.oglasi, p.oglasi.niz[i].id)!=&p.oglasi.niz[i]){
            printf("%s red %zu: dupli ID\n", putanja, i+2);
            free(p.oglasi.niz);
            return 0;
        }
    }
    free((*lista).niz);
    *lista=p.oglasi;
    return 1;
}
static int pripremi(void) {
#ifdef _WIN32
    int r = _mkdir("podaci");
#else
    int r = mkdir("podaci", 0755);
#endif
    if (r && errno != EEXIST) return 0;
    FILE *rezerva = fopen("podaci/historija.bak", "r");
    if (rezerva) {
        fclose(rezerva);
        puts("Provjerite zaostalu rezervnu kopiju historija.bak prije nastavka.");
        return 0;
    }
    int postoji = 0;
for(int i=0; i<6; i++){
    FILE *f=fopen(put[i], "r");
    if(f){
        postoji++;
        if(fclose(f)) return 0;

    }else if(errno != ENOENT) return 0;
}
//pocetak kreiranja datot
int pocetak = postoji ? 5 : 0;
    for (int i = pocetak; i < 6; i++) {
        FILE *f = fopen(put[i], "wx");
        if (!f && errno == EEXIST) continue;
        if (!f) return 0;
        int ok = fprintf(f, "%s\n", naslov[i]) > 0;
        if (fclose(f)) ok = 0;
        if (!ok) return 0;
    }
    return 1;
}
//ucitavanje svuh podataka
int kgUcitaj(Podaci*p){
    if((*p).imaIzmjena) return 0;
    if(!pripremi()){
        puts("Provjerite prava pristupa mapi podaci");
        return 0;
    }
    int zadnji = 0;
    Podaci novi = {0};
    //svih 6 dareteka
    for (int i = 0; i < 6; i++) {
        if (!citaj(&novi, i, put[i], &zadnji)) {
            kgOslobodi(&novi);
            return 0;
        }
    }
    if (!kgProvjeri(&novi)) {
        kgOslobodi(&novi);
        return 0;
    }
    kgOslobodi(p);
    *p = novi;
    return 1;
}


static void pregledStanja(Podaci podaci) {
    size_t n = podaci.kampanje.broj;
    if (!n) return;
    typedef size_t Red[4];
    Red *m;
    if (n > SIZE_MAX / sizeof *m) return;
    m = calloc(n, sizeof *m);
    if (!m) {
        puts("Nema memorije za pregled stanja.");
        return;

}
 
    puts("Kampanja | Planirani | Aktivni | Zavrseni | Otkazani");
    for (size_t i = 0; i < n; i++) {
        int id = podaci.kampanje.niz[i].id;
        for (size_t j = 0; j < podaci.oglasi.broj; j++) {
            Oglas o = podaci.oglasi.niz[j];
            if (o.kampanjaId == id) m[i][o.stanje]++;
        }
        printf("%8d | %9zu | %7zu | %8zu | %8zu\n", id, m[i][0], m[i][1], m[i][2], m[i][3]);
    }
    free(m);
}

void provjeriDatoteke(Podaci *podaci) {
    /*ukupni broj pronadenih gresaka 
if (n.brojProblema == 0) {
    puts("STATUS: Podaci su spremni za obradu.");
} else {
    puts("STATUS: Potrebna je ispravka podataka.");
}
*/
    Podaci kopija = {0};
    if ((*podaci).imaIzmjena) puts("Provjeravam samo spremljene podatke.");
    if (kgUcitaj(&kopija)) {
        printf("Provjera OK | Ugovori %zu | Kampanje %zu | Cijene %zu | Oglasi %zu | Ucinci %zu\n",
               kopija.klijenti.broj, kopija.kampanje.broj, kopija.kanali.broj,
               kopija.oglasi.broj, kopija.ucinci.broj);
        pregledStanja(kopija);
    } else puts("Provjera nije prosla. Ispravite podatke i ponovite.");
    kgOslobodi(&kopija);
}

static int greska(int tip, size_t i, const char *opis) {
    printf("%s red %zu: %s\n", put[tip], i+2, opis);
    return 0;
}

static int provjeriUgovore(Podaci podaci) {
    Klijent *ugovori = podaci.klijenti.niz;
    for (size_t i = 0; i < podaci.klijenti.broj; i++) {
        for (size_t j = 0; j < i; j++)
            if (ugovori[i].id == ugovori[j].id || !strcmp(ugovori[i].brojUgovora, ugovori[j].brojUgovora))
                return greska(0, i, "Dupli ID ili broj ugovora.");
    }
    return 1;
}

static int provjeriKampanje(Podaci podaci) {
    Klijent *ugovori = podaci.klijenti.niz;
    Kampanja *kampanje = podaci.kampanje.niz;
    for (size_t i = 0; i < podaci.kampanje.broj; i++) {
        size_t j = 0;
        while (j < podaci.klijenti.broj && ugovori[j].id != kampanje[i].ugovorId) j++;
        if (j == podaci.klijenti.broj) return greska(1, i, "Nepostojeci ugovor.");
        if (kgDatum(kampanje[i].pocetak) < kgDatum(ugovori[j].pocetak) || kgDatum(kampanje[i].kraj) > kgDatum(ugovori[j].kraj))
            return greska(1, i, "Period izvan ugovora.");
        if (ugovori[j].stanje == UGOVOR_ZATVOREN && kampanje[i].stanje != KAMPANJA_ZAVRSENA)
            return greska(1, i, "Nezavrsena kampanja zatvorenog ugovora.");
        long ostatak = ugovori[j].vrijednost;
        for (size_t h = 0; h <= i; h++) {
            if (h < i && kampanje[h].id == kampanje[i].id) return greska(1, i, "Dupli ID.");
            if (kampanje[h].ugovorId != kampanje[i].ugovorId) continue;
            if (kampanje[h].budzet > ostatak) return greska(1, i, "Prekoracen iznos ugovora.");
            ostatak -= kampanje[h].budzet;
        }
    }
    return 1;
}
static int provjeriCijene(Podaci podaci) {
    Kanal *cijene = podaci.kanali.niz;
    for (size_t i = 0; i < podaci.kanali.broj; i++) {
        for (size_t j = 0; j < i; j++) {
            if (cijene[i].id == cijene[j].id) return greska(2, i, "Dupli ID cijene.");
            if (cijene[i].sifraKanala == cijene[j].sifraKanala && kgDatum(cijene[i].datumPrimjene) == kgDatum(cijene[j].datumPrimjene))
                return greska(2, i, "Dvije cijene istog dana.");
        }
    }
    return 1;
}

static int provjeriUcinke(Podaci podaci) {
    Ucinak *ucinci = podaci.ucinci.niz;
    for (size_t i = 0; i < podaci.ucinci.broj; i++) {
        Oglas *oglas = nadjiOglas(&podaci.oglasi, ucinci[i].oglasId);
        if (!oglas) return greska(4, i, "Nepostojeci oglas.");
        Oglas pronadjeni = *oglas;
        int dan = kgDatum(ucinci[i].datum);
        if (pronadjeni.stanje == OGLAS_OTKAZAN || pronadjeni.stanje == OGLAS_PLANIRAN ||
            dan < kgDatum(pronadjeni.pocetak) || dan > kgDatum(pronadjeni.kraj))
            return greska(4, i, "Pogresno stanje ili datum ucinka.");
        if (pronadjeni.cijenaKlika <= 0) return greska(4, i, "Neispravna cijena klika.");
        long ostatak = pronadjeni.limit;
        for (size_t j = 0; j <= i; j++) {
            if (j < i && ucinci[i].id == ucinci[j].id) return greska(4, i, "Dupli ID ucinka.");
            if (ucinci[j].oglasId != pronadjeni.id) continue;
            if (j < i && kgDatum(ucinci[j].datum) == dan) return greska(4, i, "Dupli dnevni zapis.");
            if (ucinci[j].klikovi > ostatak / pronadjeni.cijenaKlika) return greska(4, i, "Trosak prelazi limit.");
            ostatak -= ucinci[j].klikovi * pronadjeni.cijenaKlika;
        }
    }
    return 1;
}

static int provjeriOglase(Podaci podaci) {
    
    size_t ukupno = podaci.oglasi.broj;
    for (size_t i = 0; i < ukupno; i++) {
        podaci.oglasi.broj = i + 1;
        Oglas *oglas = &podaci.oglasi.niz[i];
        if (nadjiOglas(&podaci.oglasi, (*oglas).id) != oglas) return greska(3, i, "Dupli ID oglasa.");
        if (!kgPravila(&podaci, *oglas)) return greska(3, i, "Neispravan oglas ili veza.");
    }
    return 1;
}

int kgProvjeri(Podaci *podaci) {
    if (!provjeriUgovore(*podaci)) return 0;
    if (!provjeriKampanje(*podaci)) return 0;
    if (!provjeriCijene(*podaci)) return 0;
    if (!provjeriUcinke(*podaci)) return 0;
    if (!provjeriOglase(*podaci)) return 0;
    return 1;
}

int kgId(ListaOglasa *lista) {
    if (!pripremi()) return 0;
    int max = 0;
    if (!citaj(NULL, 5, put[5], &max)) return 0;
    for (size_t i = 0; i < (*lista).broj; i++)
        if ((*lista).niz[i].id > max) max = (*lista).niz[i].id;
    if (max == INT_MAX) return 0;
    return max + 1;
}

static int ispisi(FILE *f, Oglas o) {
    return fprintf(f, "%d\t%d\t%d\t%s\t%d\t%d\t%ld\t%ld\t%d\n",
                   o.id, o.kampanjaId, o.sifraKanala, o.naslov, kgDatum(o.pocetak),
                   kgDatum(o.kraj), o.cijenaKlika, o.limit, o.stanje) > 0;
}
//sigurna zamjena datoteke
static int zamijeni(const char *izvor, const char *cilj){
    #ifdef _WIN32
    char bak[520];
    if(strlen(cilj)+5>sizeof bak) return 0;
    snprintf(bak, sizeof bak, "%s.bak", cilj);
    int postoji = rename(cilj, bak)==0;
    if(!postoji && errno !=ENOENT) return 0;
    if(rename(izvor, cilj)){
        if(postoji &&rename(bak, cilj))perror(bak);
        return 0;
    }
if(postoji && remove(bak)) perror(bak);
return 1;
#else
return rename(izvor, cilj)==0;
#endif
}

static int ispisiOglas(FILE *f, Oglas o) {
    return fprintf(f, "%d\t%d\t%d\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%ld\t%ld\t%d\n",
        o.id, o.kampanjaId, o.sifraKanala, o.naslov,
        o.pocetak.dan, o.pocetak.mjesec, o.pocetak.godina,
        o.kraj.dan, o.kraj.mjesec, o.kraj.godina,
        o.cijenaKlika, o.limit, o.stanje) > 0;
}
//cuvanje ogkasa u datoreku
int sacuvajOglase(ListaOglasa *lista, const char *ime){
    char tmp[512];
    if(strlen(ime)+5>sizeof tmp) return 0;
    snprintf(tmp, sizeof tmp, "%s.tmp", ime);
    FILE *f=fopen(tmp, "wx");
    if(!f) return 0;
    int ok=fprintf(f, "%s\n", naslov[3])>0;
    for(size_t i=0; ok && i<(*lista).broj; i++)ok=ispisiOglas(f,(*lista).niz[i]);
    if(fclose(f))ok=0;
    if(ok && zamijeni(tmp, ime)) return 1;
    remove(tmp);
    return 0;
}
//promjeneoglas
static int dnevnik(Oglas *stari, Oglas o, const char *radnja){
    FILE *ulaz=fopen(put[5], "r");
    if(!ulaz) return 0;
    FILE *izlaz =fopen("podaci/promjene.tmp", "wx");
    if(!izlaz){
        fclose(ulaz);
        return 0;
    }
    char red[1024];
    int ok = 1;
    //kop postijece historije
    while (ok && fgets(red, sizeof red, ulaz)) {
        if (fputs(red, izlaz) == EOF) ok = 0;
        if (!strchr(red, '\n') && fputc('\n', izlaz) == EOF) ok = 0;
    }
    if (ferror(ulaz)) ok = 0;
    if (fclose(ulaz)) ok = 0;
    //cuvanje stanja oglas
    if (ok && stari) {
        if (fputs("PRIJE\t", izlaz) == EOF) ok = 0;
        if (ok) ok = ispisi(izlaz, *stari);
    }
    //nov promjene
    if (ok) ok = fprintf(izlaz, "%s\t", radnja) > 0 && ispisi(izlaz, o);
    if (fclose(izlaz)) ok = 0;
    if (!ok) remove("podaci/promjene.tmp");
    return ok;

}
//potvrda promjene
int kgPotvrdi(ListaOglasa *lista, Oglas o, const char *radnja, int brisi){
    ListaOglasa nova={0};
    Oglas *stari=nadjiOglas(lista, o.id);
    int ok = 1;
    for (size_t i = 0; ok && i < (*lista).broj; i++) {
        Oglas a = (*lista).niz[i];
        if (a.id == o.id && brisi) continue;
        if (a.id == o.id) a = o;
        ok = kgDodaj(&nova, a);
    }
    if (ok && !stari && !brisi) ok = kgDodaj(&nova, o);
    const char *tmp = "podaci/promjene.tmp";
    const char *bak = "podaci/historija.bak";
    int zadnji = 0;
    if (ok) ok = pripremi() && citaj(NULL, 5, put[5], &zadnji) && dnevnik(stari, o, radnja);
    if (ok) {
        if (rename(put[5], bak)) ok = 0;
        else {
if(rename(tmp, put[5])!=0)ok=0;
if(ok)ok=sacuvajOglase(&nova, put[3]);
if(!ok && !zamijeni(bak, put[5])) puts("Vratite historiju iz historija.bak");
if(ok && remove(bak)) puts("Provjerite historija.bak");
}
if (!ok) remove(tmp);
    }
    if(!ok){
        free(nova.niz);
        return 0;
    }
    free((*lista).niz);
    *lista=nova;
    return 1;
}














