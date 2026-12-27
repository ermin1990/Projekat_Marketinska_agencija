#include "ucinak.h"

#include <stdio.h>
#include<stdlib.h>
#include<string.h>

#define DATOTEKA_UCINCI "podaci/ucinak.txt"
#define PRIVREMENA_DATOTEKA "podaci/ucinak_tmp.txt"

/*void meniUcinak(Podaci *podaci)
{
    (void)podaci;
    printf("\nDnevni učinak oglasa: ovaj dio je još u izradi.\n");
*/

/*Vraća dužinu teksta(broji do '\0')*/
static int duzinaTeksta(const char *tekst){
    int i=0;
    while(tekst[i]!='\0'){
        i++;
    }
    return i;
}

static void kopirajTekst(char*dest,const char *src,int max){
    int i=0;
    while(src[i]!='\0' && i<max-1){
        dest[i]= src[i];
        i++;
    }
    dest[i]='\0';
}

static void ukloniNoviRed(char*tekst){
    int duzina=duzinaTeksta(tekst);
    while(duzina>0 && (tekst[duzina-1]=='\n' || tekst[duzina-1]=='\r')){
        tekst[duzina-1]='\0';
        duzina--;
    }
}
 /* tt */
static int ucitajLiniju(char*tekst,int velicina){
    if(fgets(tekst,velicina,stdin)==NULL){
        return 0;
    }
    ukloniNoviRed(tekst);
    return 1;
}

static int ucitajCijeli(const char *poruka,int *vrijednost){
    char linija[DUZINA_TEKSTA];
    char *kraj;
    long broj;
    
    printf("%s",poruka);
    if(!ucitajLiniju(linija,DUZINA_TEKSTA)){
        return 0;
    }

    if(linija[0]=='\0'){
        return 0;
    }

    broj=strtol(linija,&kraj,10);
    if(kraj==linija || *kraj !='\0'){
        return 0;
    }
    *vrijednost =(int)broj;
    return 1;
}

static int ucitajNovac(const char*poruka,long *feninzi){
    char linija[DUZINA_TEKSTA];
    char *kraj;
    long km=0;
    long f=0;
    int znak=1;
    int i=0;
    int decimale=0;
    int imaDecimalni=0;

    printf("%s",poruka);

    if(!ucitajLiniju(linija,DUZINA_TEKSTA)){
        return 0;
    }

    if(linija[0]=='\0'){
        return 0;
    }

    if(linija[0]=='-'){
        znak=-1;
        i=1;
    }
    
    if(linija[i]<'0'|| linija[i]>'9'){
        return 0;
    }

    km=strtol(&linija[i], &kraj, 10);
    if(kraj==&linija[i]){
        return 0;
    }

    if(*kraj =='-'||*kraj==','){
        char *p=kraj+1;
        imaDecimalni=1;
        while(*p>='0'&& *p<='9' && decimale<2){
            f=f*10+(*p-'0');
            decimale++;
            p++;
    }
    if(decimale==1){
        f=f*10;
    }
    while(*p>='0' && *p<='9'){
        p++;
    }
    if(*p!='\0'){
        return 0;
    }
 }else if(*kraj !='\0'){
    return 0;
 }

 if(imaDecimalni && decimale ==0){
    return 0;
 }
  *feninzi=znak*(km*100+f);
  return 1;

}

static int ucitajDatum(const char *poruka,Datum *datum){
    char linija[DUZINA_TEKSTA];
    int d,m,g;

    printf("%s",poruka);
    if(!ucitajLiniju(linija,DUZINA_TEKSTA)){
        return 0;
    }

    if(sscanf(linija,"%d.%d.%d.",&d,&m,&g)==3 ||
       sscanf(linija,"%d.%d.%d",&d,&m,&g)==3 ||
       sscanf(linija,"%d %d %d",&d,&m,&g)==3){
        datum->dan=d;
        datum->mjesec=m;
        datum->godina=g;
        return 1;
       }
       return 0;
}

static void ispisiNovac(long feninzi){
    long aps=feninzi;
    if(aps<0){
        printf("-");
        aps=-aps;

    }
    printf("%ld.%02ld KM",aps/100,aps%100);
}

static int datumIspravan(Datum d){
    int maxDan=31;
    int prestupna=0;
    
    if(d.godina<2000 || d.godina>2100)return 0;
    if(d.mjesec<1 || d.mjesec>12)return 0;

    if(d.mjesec == 4 || d.mjesec ==6 || d.mjesec==9 || d.mjesec==11){
        maxDan=30;
    }else if(d.mjesec==2){
        if((d.godina%4==0 && d.godina % 100 !=0)||(d.godina%400 ==0)){
            prestupna=1;
        }
        if(prestupna==1){
            maxDan=29;
        }else{
            maxDan=28;
        }

    }
    if(d.dan<1 || d.dan>maxDan)return 0;
    return 1;
}

static int uporediDatume(Datum a, Datum b){
    if(a.godina !=b.godina){
        if(a.godina<b.godina)return -1;
        return 1;
    }
    if(a.mjesec !=b.mjesec){
        if(a.mjesec<b.mjesec)return -1;
        return 1;
    }
    if(a.dan !=b.dan){
        if(a.dan<b.dan)return -1;
        return 1;
    }
    return 0;
}

static int datumUPeriodu(Datum d, Datum pocetak, Datum kraj){
    if(uporediDatume(d,pocetak)<0)return 0;
    if(uporediDatume(d,kraj)>0)return 0;
    return 1;
}

static int potvrda(const char*poruka){
    char linija[DUZINA_TEKSTA];
    printf("%s",poruka);
    if(!ucitajLiniju(linija,DUZINA_TEKSTA)){
        return 0;
    }
    if(linija[0]=='d'|| linija[0]=='D'){
        return 1;
    }
    return 0;
}

static Oglas *nadjiOglas(Podaci *podaci, int oglasId) {
    int i;
    int brojOglasa = podaci->oglasi.broj;
    for (i = 0; i < brojOglasa; i++) {
        if (podaci->oglasi.niz[i].id == oglasId) {
            return &podaci->oglasi.niz[i];
        }
    }
    return NULL;
}

static Kanal *nadjiKanal(Podaci *podaci, int sifraKanala) {
    int i;
    int brojKanala = podaci->kanali.broj;
    for (i = 0; i < brojKanala; i++) {
        if (podaci->kanali.niz[i].sifraKanala == sifraKanala) {
            return &podaci->kanali.niz[i];
        }
    }
    return NULL;
}

static const char*nazivKanala(Podaci *podaci,int sifraKanala){
    Kanal *k=nadjiKanal(podaci,sifraKanala);
    if(k==NULL){
        return "Nepoznat kanal";
    }
    return k->naziv;
}

static int nadjiIndeksUcinka(ListaUcinaka*lista,int id){
    int i;
    int broj=lista->broj;
    for(i=0;i<broj;i++){
        if(lista->niz[i].id==id){
            return i;
        }

    }
    return -1;

}
static int postojiZapisZaDan(ListaUcinaka *lista, int oglasId, Datum datum, int preskociId) {
    int i;
    int broj = lista->broj;
    for (i = 0; i < broj; i++) {
        if (lista->niz[i].id == preskociId) {
            continue;
        }
        if (lista->niz[i].oglasId == oglasId && uporediDatume(lista->niz[i].datum, datum) == 0) {
            return 1;
        }
    }
    return 0;
}


static int sljedeciIdUcinak(ListaUcinaka *lista){
    int i;
    int maxId=0;
    int broj=lista->broj;
    for(i=0; i<broj;i++){
        if(lista->niz[i].id>maxId){
            maxId=lista->niz[i].id;
        }
    }
    return maxId +1;
}

static int osigurajKapacitet(ListaUcinaka *lista){
    Ucinak *noviNiz;
    int noviKapacitet;
    int broj=lista->broj;
    int kapacitet=lista->kapacitet;

    if(broj<kapacitet){
        return 1;
    }
    if(kapacitet==0){
        noviKapacitet=4;
        noviNiz=(Ucinak *)malloc(noviKapacitet*sizeof(Ucinak));
    }else{
        noviKapacitet=kapacitet*2;
        noviNiz=(Ucinak*)realloc(lista->niz,noviKapacitet*sizeof(Ucinak));
    }
    if(noviNiz==NULL){
        printf("Greska:nema dovoljno memorije.\n");
        return 0;
    }

    lista->niz=noviNiz;
    lista->kapacitet=noviKapacitet;
    return 1;
}

static long trosakZapisa(Podaci *podaci, const Ucinak *u) {
    Oglas *oglas = nadjiOglas(podaci, u->oglasId);
    if (oglas == NULL) {
        return 0;
    }
    return (long)u->klikovi * oglas->cijenaKlika;
}

static void ispisiUcinak(Podaci *podaci, const Ucinak *u) {
    long trosak = trosakZapisa(podaci, u);

    printf("ID:%d | Oglas:%d | Datum:", u->id, u->oglasId);
    ispisiDatum(u->datum);
    printf(" | Prikazi:%d | Klikovi:%d | Kupovine:%d | Prihod:", u->prikazi, u->klikovi, u->kupovine);
    ispisiNovac(u->prihod);
    printf(" | Trosak:");
    ispisiNovac(trosak);
    printf(" | Napomena:%s\n", u->napomena);
}

