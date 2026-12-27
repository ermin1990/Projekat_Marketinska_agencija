#include "ucinak.h"
#include "unos.h"
#include "oglas.h"

#include <stdio.h>
#include<stdlib.h>
#include<string.h>

#define DATOTEKA_UCINCI "podaci/ucinak.txt"
#define PRIVREMENA_DATOTEKA "podaci/ucinak_tmp.txt"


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

    if(*kraj =='.'||*kraj==','){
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
    Oglas *oglas = nadjiOglas(&podaci->oglasi, u->oglasId);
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
/*-------FUNKCIJE IZ HEADERA-------*/

long trosakOglasa(Podaci *podaci,int oglasId){
    int i;
    long ukupno=0;
    int broj=podaci->ucinci.broj;
    Oglas *oglas = nadjiOglas(&podaci->oglasi, oglasId);

    if(oglas==NULL){
        return 0;
    }

    for(i =0;i<broj;i++){
        if(podaci->ucinci.niz[i].oglasId ==oglasId){
            ukupno+=(long)podaci->ucinci.niz[i].klikovi *oglas->cijenaKlika;
        }
    }
    
    return ukupno;
}

ProvjeraTroska provjeriTrosak(Podaci *podaci,int oglasId,Datum datum,int noviBrojKlikova){
    
    ProvjeraTroska p;
    Oglas *oglas;
    int i;
    int broj;
    long ukupno=0;
    long prethodni=0;

    p.oglasPostoji=0;
    p.prethodniTrosak=0;
    p.noviUkupniTrosak=0;
    p.limit=0;

    oglas = nadjiOglas(&podaci->oglasi, oglasId);
    if(oglas==NULL){
        return p;
    }

    p.oglasPostoji=1;
    p.limit=oglas->limit;
    broj=podaci->ucinci.broj;

    for(i=0;i<broj;i++){
        if(podaci->ucinci.niz[i].oglasId==oglasId){
            long trosak=(long)podaci->ucinci.niz[i].klikovi*oglas->cijenaKlika;
            if(uporediDatume(podaci->ucinci.niz[i].datum,datum)==0){
                prethodni=trosak;
            }
            ukupno+=trosak;
        }
    }
    p.prethodniTrosak=prethodni;
    p.noviUkupniTrosak=ukupno-prethodni+(long)noviBrojKlikova*oglas->cijenaKlika;
    return p;
}

int ucitajUcinke(ListaUcinaka *lista,const char *putanja){
    FILE *f;
    char linija[512];
    int brojReda=0;

    lista->niz=NULL;
    lista->broj=0;
    lista->kapacitet=0;
    
    f=fopen(putanja,"r");
    if(f==NULL){

        return 1;
    }

    while(fgets(linija,sizeof(linija),f)!=NULL){
        Ucinak u;
        int procitano;
        char napomena[DUZINA_TEKSTA];

        brojReda++;
        ukloniNoviRed(linija);

        if(brojReda==1){
            continue; /*zaglavlje*/
        }
        if(linija[0]=='\0'){
            continue;
        }

        napomena[0] = '\0';
        procitano = sscanf(linija, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%ld\t%99[^\t\n]",
                           &u.id, &u.oglasId, &u.datum.dan, &u.datum.mjesec, &u.datum.godina,
                           &u.prikazi, &u.klikovi, &u.kupovine, &u.prihod, napomena);

        if (procitano < 9) {
        printf("Upozorenje: neispravan red %d u %s.\n", brojReda, putanja);
        continue;
        }
        if (procitano == 9) {
            napomena[0] = '\0';
        }
        kopirajTekst(u.napomena,napomena,DUZINA_TEKSTA);

        if(!datumIspravan(u.datum)){
            printf("Upozorenje:neispravan datum u redu %d.\n",brojReda);
            continue;
        }
        if(u.prikazi<0 || u.klikovi<0 || u.kupovine <0 || u.prihod<0){
            printf("Upozorenje:negativna vrijednost u redu %d.\n",brojReda);
            continue;
        }
        if(u.kupovine>u.klikovi || u.klikovi>u.prikazi){
            printf("Upozorenje:los odnost priakzi/klikovi/kupovine u redu %d.\n",brojReda);
            continue;
        }
        if (nadjiIndeksUcinka(lista, u.id) != -1) {
        printf("Upozorenje: duplikat ID %d u redu %d.\n", u.id, brojReda);
        continue;
        }
        if (postojiZapisZaDan(lista, u.oglasId, u.datum, -1)) {
            printf("Upozorenje: duplikat oglas+datum u redu %d.\n", brojReda);
            continue;
        }
        if(!osigurajKapacitet(lista)){
            fclose(f);
            return 0;
        }
        lista->niz[lista->broj]=u;
        lista->broj++;

    }
     
    fclose(f);
    return 1;  
}

int sacuvajUcinke(ListaUcinaka*lista,const char*putanja){
    FILE *f;
    int i;
    int broj=lista->broj;
    
    f=fopen(PRIVREMENA_DATOTEKA,"w");
    if(f==NULL){
        printf("Greska:ne mogu otvoriti privremenu datoteku.\n");
        return 0;
    }
    fprintf(f, "id\toglasId\tdan\tmjesec\tgodina\tprikazi\tklikovi\tkupovine\tprihod\tnapomena\n");

    for (i = 0; i < broj; i++) {
        Ucinak *u = &lista->niz[i];
        fprintf(f, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%ld\t%s\n",
                u->id, u->oglasId, u->datum.dan, u->datum.mjesec, u->datum.godina,
                u->prikazi, u->klikovi, u->kupovine, u->prihod, u->napomena);
    }

    if (fclose(f) != 0) {
        printf("Greska: ne mogu zatvoriti privremenu datoteku.\n");
        return 0;
    }

    remove(putanja);
    if(rename(PRIVREMENA_DATOTEKA,putanja)!=0){
        printf("Greska:ne mogu sacuvati datoteku %s.\n",putanja);
        return 0;
    }
    return 1;

}

/*-------------------CRUD/MENI-----------------*/

static void dodajUcinak(Podaci *podaci){
    Ucinak u;
    Oglas *oglas;
    ProvjeraTroska provjera;

    printf("\n----Dodavanje dnevnog ucinka----\n");

    if(!ucitajCijeli("ID oglasa:",&u.oglasId)){
        printf("Neispravan unos ID oglasa.\n");
        return;
    }

    oglas=nadjiOglas(&podaci->oglasi,u.oglasId);
    if(oglas==NULL){
        printf("Oglas ne postoji.\n");
        return;
    }

    if(oglas->stanje !=OGLAS_AKTIVAN){
        printf("Oglas nije aktivan.\n");
        return;
    }

    if(!ucitajDatum("Datum(dd.mm.gggg):",&u.datum)){
        printf("Neispravan format datuma.\n");
        return;
    }

    if(!datumIspravan(u.datum)){
        printf("Datum nije ispravan.\n");
        return;
    }

     if (!datumUPeriodu(u.datum, oglas->pocetak, oglas->kraj)) {
        printf("Datum nije u periodu trajanja oglasa.\n");
        return;
    }
    if (postojiZapisZaDan(&podaci->ucinci, u.oglasId, u.datum, -1)) {
        printf("Za ovaj oglas vec postoji zapis za taj datum.\n");
        return;
    }

    if (!ucitajCijeli("Broj prikaza: ", &u.prikazi) || u.prikazi < 0) {
        printf("Neispravan broj prikaza.\n");
        return;
    }

    if(!ucitajCijeli("Broj klikova: ",&u.klikovi)|| u.klikovi<0){
        printf("Neispravan broj klikova.\n");
        return;
    }

        if (!ucitajCijeli("Broj kupovina: ", &u.kupovine) || u.kupovine < 0) {
        printf("Neispravan broj kupovina.\n");
        return;
    }

    if(!(u.kupovine<=u.klikovi && u.klikovi<=u.prikazi)){
        printf("Neispravno:mora vrijediti kupovine <=klikovi <=prikazi.\n");
        return;
    }

    if(!ucitajNovac("Pripisani prihod(KM):",&u.prihod)|| u.prihod<0){
        printf("Neispravan prihod.\n");
        return;
    }

    printf("Napomena(moze prazno):");
    if(!ucitajLiniju(u.napomena,DUZINA_TEKSTA)){
        u.napomena[0]='\0';
    }

    if (oglas->cijenaKlika > 0 && u.klikovi > 2000000000L / oglas->cijenaKlika) {
        printf("Broj klikova je prevelik za obracun.\n");
        return;
    }

    provjera=provjeriTrosak(podaci,u.oglasId,u.datum,u.klikovi);
    if(!provjera.oglasPostoji){
        printf("oglas ne postoji.\n");
        return;
    }

    printf("\nNovi trosak:");
    ispisiNovac((long)u.klikovi*oglas->cijenaKlika);
    printf("\nPreostali limit: ");
    ispisiNovac(provjera.limit-provjera.noviUkupniTrosak);
    printf("\n");

    if(provjera.noviUkupniTrosak >provjera.limit){
        printf("Unos se odbija:novi ukupni trosak prelazi limit oglasa.\n");
        return;
    }

    if(!potvrda("Sacuvati unos?(d/n):")) {
        printf("Unos je odsutan.\n");
        return;

    }

    if(!osigurajKapacitet(&podaci->ucinci)){
        return;
    }

    u.id=sljedeciIdUcinak(&podaci->ucinci);
    podaci->ucinci.niz[podaci->ucinci.broj]=u;
    podaci->ucinci.broj++;
    podaci->imaIzmjena=1;

    if(u.kupovine>0){
        long trosak=(long)u.klikovi*oglas->cijenaKlika;
        printf("Trosak po kupovini:");
        ispisiNovac(trosak /u.kupovine);
        printf("\n");
        printf("Razlika prihoda i troska oglasavanja:");
        ispisiNovac(u.prihod-trosak);
        printf("\n");

    }else{
        printf("Trosak po kupovini:nema kupovina.\n");
    }

    if(sacuvajUcinke(&podaci->ucinci,DATOTEKA_UCINCI)){
        printf("Ucinak je sacuvan(ID %d).\n",u.id);
    }else{
        printf("Ucinak je dodat u memoriju,ali spremanje nije uspijelo.\n");
    }
}
static void pregledUcinka(Podaci *podaci){
    int i;
    int broj=podaci->ucinci.broj;

    printf("\n-----Pregled svih ucinaka-----\n");
    if(broj==0){
        printf("Nema zapisa o ucinku.\n");
        return;
    }

    for(i=0;i<broj;i++){
        ispisiUcinak(podaci,&podaci->ucinci.niz[i]);
    }
}

static void pretragaUcinka(Podaci *podaci) {
    int id;
    int indeks;
    Ucinak *u;
    Oglas *oglas;
    long trosak;

    printf("\n--- Pretraga ucinka po ID ---\n");
    if (!ucitajCijeli("Unesite ID ucinka: ", &id)) {
        printf("Neispravan ID.\n");
        return;
    }

    indeks=nadjiIndeksUcinka(&podaci->ucinci,id);
    if(indeks<0){
        printf("Ucinak sa tim ID ne postoji.\n");
        return;
    }

    u=&podaci->ucinci.niz[indeks];
    oglas=nadjiOglas(&podaci->oglasi,u->oglasId);
    trosak=trosakZapisa(podaci,u);

    printf("Pronadjen zapis:\n");
    ispisiUcinak(podaci,u);
    
    if(oglas!=NULL){

        printf("Obracun:%d klikova x",u->klikovi);
        ispisiNovac(oglas->cijenaKlika);
        printf(" = ");
        ispisiNovac(trosak);
        printf("\n");
    }

    if(u->prikazi>0){
        long procenat=((long)u->klikovi *10000)/u->prikazi;
        printf("Udio klikova u prikazima: %ld.%02ld %% \n",procenat /100,procenat%100);
    }else{
        printf("Udio klikova u prikazima:nema podataka\n");
    }

    if(u->kupovine >0){
        printf("Trosak po kupovini:");
        ispisiNovac(trosak/u->kupovine);
        printf("\n");
    }else{
        printf("Trosak po kupovini:nema kupovina.\n");
    }
}

static void izmjenaUcinaka(Podaci *podaci){
    int id,indeks;
    int i;
    Ucinak stari;
    Ucinak novi;
    Oglas *oglas;
    ProvjeraTroska provjera;
    char linija[DUZINA_TEKSTA];

    printf("\n----Izmjena ucinka----\n");
    if(!ucitajCijeli("Unesite ID ucinka za izmjenu:",&id)){
        printf("Neispravan ID.\n");
        return;
    }

    indeks = nadjiIndeksUcinka(&podaci->ucinci, id);
    if (indeks < 0) {
        printf("Ucinak sa tim ID ne postoji.\n");
        return;
    }

    stari=podaci->ucinci.niz[indeks];
    novi=stari;

    printf("Stari zapis:\n");
    ispisiUcinak(podaci,&stari);
    printf("Unesite nove vrijednosti (Enter = zadrzi staru vrijednost).\n");

    printf("Novi broj prikaza [%d]: ", stari.prikazi);
    if (ucitajLiniju(linija, DUZINA_TEKSTA) && linija[0] != '\0') {
        char *kraj;
        long v = strtol(linija, &kraj, 10);
        if (*kraj != '\0' || v < 0) {
            printf("Neispravan unos.\n");
            return;
        }
        novi.prikazi = (int)v;
    }

    printf("Novi broj klikova [%d]: ", stari.klikovi);
    if (ucitajLiniju(linija, DUZINA_TEKSTA) && linija[0] != '\0') {
        char *kraj;
        long v = strtol(linija, &kraj, 10);
        if (*kraj != '\0' || v < 0) { printf("Neispravan unos.\n"); return; }
        novi.klikovi = (int)v;
    }

    printf("Novi broj kupovina [%d]: ", stari.kupovine);
    if (ucitajLiniju(linija, DUZINA_TEKSTA) && linija[0] != '\0') {
        char *kraj;
        long v = strtol(linija, &kraj, 10);
        if (*kraj != '\0' || v < 0) { printf("Neispravan unos.\n"); return; }
        novi.kupovine = (int)v;
    }

    printf("Novi prihod u feningima [%ld]: ", stari.prihod);
    if (ucitajLiniju(linija, DUZINA_TEKSTA) && linija[0] != '\0') {
        char *kraj;
        long v = strtol(linija, &kraj, 10);
        if (*kraj != '\0' || v < 0) { printf("Neispravan unos.\n"); return; }
        novi.prihod = v;
    }

    printf("Nova napomena[%s]:",stari.napomena);
    if(ucitajLiniju(linija,DUZINA_TEKSTA)&& linija[0]!='\0'){
        kopirajTekst(novi.napomena,linija,DUZINA_TEKSTA);
    }

    oglas=nadjiOglas(&podaci->oglasi,novi.oglasId);
    if(oglas==NULL){
        printf("Oglas ne postoji.\n");
        return;
    }
    if(novi.kupovine>novi.klikovi || novi.klikovi>novi.prikazi){
        printf("Neispravno:mora vrijediti kupovine<=klikovi<=prikazi.\n");
        return;
    }

    if (oglas->cijenaKlika > 0 && novi.klikovi > 2000000000L / oglas->cijenaKlika) {
        printf("Broj klikova je prevelik za obracun.\n");
        return;
    }

    for(i =indeks;i<(int)podaci->ucinci.broj-1;i++){
        podaci->ucinci.niz[i]=podaci->ucinci.niz[i+1];
    }
    podaci->ucinci.broj--;
    provjera=provjeriTrosak(podaci,novi.oglasId,novi.datum,novi.klikovi);

    for(i=(int)podaci->ucinci.broj;i>indeks;i--){
        podaci->ucinci.niz[i]=podaci->ucinci.niz[i-1];
    }

    podaci->ucinci.niz[indeks]=stari;
    podaci->ucinci.broj++;

    printf("\nStara vrijednost:klikovi=%d,trosak=",stari.klikovi);
    ispisiNovac((long)stari.klikovi*oglas->cijenaKlika);
    printf("\nNova vrijednost:klikovi=%d,trosak=",novi.klikovi);
    ispisiNovac((long)novi.klikovi *oglas->cijenaKlika);
    printf("\nPredlozeni ukupni trosak oglasa:");
    ispisiNovac(provjera.noviUkupniTrosak);
    printf("/ limit: ");
    ispisiNovac(provjera.limit);
    printf("\n");


    if(provjera.noviUkupniTrosak>provjera.limit){
        printf("Ispravka se odbija: novi trosak bi presao limit. Stari zapis ostaje.\n");
        return;
    }

    if(!potvrda("Potvrditi izmjenu?(d/n):")){
        printf("Izmjena odustala.\n");
        return;
    }

    if(novi.napomena[0]=='\0'){
        kopirajTekst(novi.napomena,"Ispravka",DUZINA_TEKSTA);
    }

    podaci->ucinci.niz[indeks]=novi;
    podaci->imaIzmjena=1;

    if(sacuvajUcinke(&podaci->ucinci,DATOTEKA_UCINCI)){
        printf("Izmjena je sacuvana.\n");

    }else{
        printf("Izmjena je u memoriji,ali spremanje nije uspjelo.\n");

    }
}

static void brisanjeUcinka(Podaci *podaci){
    int id,indeks;
    int i;
    Ucinak *u;
    Oglas *oglas;
    long trosakZap;
    long ukupnoPrije;
    long ukupnoPoslije;

    printf("\n---Brisanje ucinka---\n");

    if(!ucitajCijeli("Unesite ID ucinka za brisanje:",&id)){
        printf("Neispravan ID.\n");
        return;
    }

    indeks=nadjiIndeksUcinka(&podaci->ucinci,id);
    if(indeks<0){
        printf("Ucinak sa tim ID ne postoji.\n");
        return;
    }

    u = &podaci->ucinci.niz[indeks];
    oglas = nadjiOglas(&podaci->oglasi, u->oglasId);
    trosakZap = trosakZapisa(podaci, u);
    ukupnoPrije = trosakOglasa(podaci, u->oglasId);
    ukupnoPoslije = ukupnoPrije - trosakZap;

    printf("Zapis koji se brise:\n");
    ispisiUcinak(podaci,u);
    printf("\nPregled promjene zbirnih pokazatelja:\n");
    printf("Ukupni trosak oglasa prije brisanja:");
    ispisiNovac(ukupnoPrije);
    printf("\nUkupni trosak oglas poslije brisanaj:");
    ispisiNovac(ukupnoPoslije);
    printf("\n");

    if(oglas !=NULL && oglas->stanje==OGLAS_ZAVRSEN){
        printf("Napomena:oglas je zavrsen.Bolje je cuvati historiju.\n");
    }

    if(!potvrda("Potvrditi brisanje?(d/n):")){
        printf("Brisanje je odustalo.\n");
        return;
    }

    for(i=indeks;i<(int)podaci->ucinci.broj-1;i++){
        podaci->ucinci.niz[i]=podaci->ucinci.niz[i+1];
    }
    podaci->ucinci.broj--;
    podaci->imaIzmjena=1;

    if(sacuvajUcinke(&podaci->ucinci,DATOTEKA_UCINCI)){
        printf("Zapis je obrisan.\n");
    }else{
        printf("Zapis je obrisan iz memorije,ali spremanje nije uspijelo.\n");
    }   
}

/* Filtriranje zapisa po oglasu ili po periodu. */
static void filtriranjeUcinka(Podaci *podaci){
    int izbor;
    int oglasId;
    Datum od,doDatuma;
    int i;
    int broj=podaci->ucinci.broj;
    int nadjeno=0;

     printf("\n--- Filtriranje ucinaka ---\n");
    printf("1. Po oglasu\n");
    printf("2. Po periodu\n");
    printf("0. Nazad\n");
    if (!ucitajCijeli("Izbor: ", &izbor)) {
        printf("Neispravan izbor.\n");
        return;
    }

    if(izbor==1){
        if(!ucitajCijeli("Unesite ID oglasa:", &oglasId)){
            printf("Neispravan ID.\n");
            return;
        }
        for(i=0;i<broj;i++){
            if(podaci->ucinci.niz[i].oglasId==oglasId){
                ispisiUcinak(podaci,&podaci->ucinci.niz[i]);
                nadjeno=1;
            }
        }
    }else if(izbor==2){
        if (!ucitajDatum("Od datuma (dd.mm.gggg): ", &od) || !datumIspravan(od)) {
            printf("Neispravan datum.\n");
            return;
        }
        if (!ucitajDatum("Do datuma (dd.mm.gggg): ", &doDatuma) || !datumIspravan(doDatuma)) {
            printf("Neispravan datum.\n");
            return;
        }
        for(i=0;i<broj;i++){
            if(datumUPeriodu(podaci->ucinci.niz[i].datum,od,doDatuma)){
                ispisiUcinak(podaci,&podaci->ucinci.niz[i]);
                nadjeno=1;
            }       
        }
    }else{
        return;
    }
    if(nadjeno==0){
        printf("Nema zapisa za zadati filter.\n");
    }
}

/* Sortira zapise (bubble sort). */
static void sortiranjeUcinka(Podaci *podaci){
    int izbor;
    int i;
    int j;
    int broj=podaci->ucinci.broj;

    printf("\n--- Sortiranje ucinaka ---\n");
    printf("1. Po datumu (rastuce)\n");
    printf("2. Po trosku (opadajuce)\n");
    printf("3. Po broju kupovina (opadajuce)\n");
    printf("0. Nazad\n");
    if (!ucitajCijeli("Izbor: ", &izbor)) {
        printf("Neispravan izbor.\n");
        return;
    }
    if (izbor != 1 && izbor != 2 && izbor != 3) {
        return;
    }
    if (broj < 2) {
        printf("Nema dovoljno zapisa za sortiranje.\n");
        return;
    }

    for(i=0;i<broj-1;i++){
        for(j=0;j<broj-1-i;j++){
            int zamijeni=0;
            Ucinak a=podaci->ucinci.niz[j];
            Ucinak b=podaci->ucinci.niz[j+1];

            if(izbor==1){
                if(uporediDatume(a.datum,b.datum)>0){
                    zamijeni=1;
                }
            }else if(izbor==2){
                long ta=trosakZapisa(podaci,&a);
                long tb=trosakZapisa(podaci,&b);

                if(ta<tb){
                    zamijeni=1;
                }
            }else{
                if(a.kupovine<b.kupovine){
                    zamijeni=1;
                }

            }
            if(zamijeni==1){
                Ucinak tmp=podaci->ucinci.niz[j];
                podaci->ucinci.niz[j]=podaci->ucinci.niz[j+1];
                podaci->ucinci.niz[j+1]=tmp;
            }
        }
    }
    podaci->imaIzmjena=1;
    printf("Zapisi su sortirani.\n");
    pregledUcinka(podaci);

}

void meniUcinak(Podaci *podaci) {
    int izbor = -1;

    do {
        printf("\n=== DNEVNI UCINAK OGLASA ===\n");
        printf("1. Dodaj ucinak\n");
        printf("2. Pregled svih ucinaka\n");
        printf("3. Pretraga po ID\n");
        printf("4. Izmjena ucinka\n");
        printf("5. Brisanje ucinka\n");
        printf("6. Filtriranje\n");
        printf("7. Sortiranje\n");
        printf("0. Nazad\n");

        if (!ucitajCijeli("Izbor: ", &izbor)) {
            printf("Neispravan unos.\n");
            izbor = -1;
            continue;
        }

        switch (izbor) {
            case 1:
                dodajUcinak(podaci);
                break;
            case 2:
                pregledUcinka(podaci);
                break;
            case 3:
                pretragaUcinka(podaci);
                break;
            case 4:
                izmjenaUcinaka(podaci);
                break;
            case 5:
                brisanjeUcinka(podaci);
                break;
            case 6:
                filtriranjeUcinka(podaci);
                break;
            case 7:
                sortiranjeUcinka(podaci);
                break;
            case 0:
                
                break;
            default:
                printf("Nepostojeca opcija.\n");
                break;
        }

    } while (izbor != 0);
}

/* ---------- ZBIRNI IZVJESTAJ (opcija 6) ---------- */

static void detaljOglasaIzvjestaj(Podaci *podaci){
    int oglasId;
    Oglas *oglas;
    int i;
    int broj=podaci->ucinci.broj;
    int nadjeno=0;
    long ukupnoTrosak=0;
    int ukupnoKlikovi=0;
    int ukupnoPrikazi=0;
    int ukupnoKupovine=0;
    long ukupnoPrihod=0;

    if(!ucitajCijeli("Unesite ID oglasa:",&oglasId)){
        printf("Neispravan ID.\n");
        return;
        
    }

    oglas=nadjiOglas(&podaci->oglasi,oglasId);
    if(oglas==NULL){
        printf("Oglas ne postoji.\n");
        return;
    }
    printf("\n===Detalj oglasa %d(%s)===\n",oglas->id,oglas->naslov);
    printf("Kampanja ID: %d\n",oglas->kampanjaId);
    printf("Kanal: %d (%s)\n", oglas->sifraKanala, nazivKanala(podaci, oglas->sifraKanala));
    printf("Ugovorena cijena klika: ");
    ispisiNovac(oglas->cijenaKlika);
    printf("\nLimit:");
    ispisiNovac(oglas->limit);
    printf("\n\nDnevni zapisi:\n");

    for(i=0;i<broj;i++){
        Ucinak *u=&podaci->ucinci.niz[i];
        if(u->oglasId==oglasId){
            long trosak=(long)u->klikovi*oglas->cijenaKlika;
            nadjeno=1;
            ukupnoTrosak+=trosak;
            ukupnoKlikovi+=u->klikovi;
            ukupnoPrikazi+=u->prikazi;
            ukupnoKupovine+=u->kupovine;

            printf("-");
            ispisiDatum(u->datum);
            printf(": prikazi=%d, klikovi=%d, kupovine=%d, prihod=", u->prikazi, u->klikovi, u->kupovine);
            ispisiNovac(u->prihod);
            printf(", trosak=%d x ", u->klikovi);
            ispisiNovac(oglas->cijenaKlika);
            printf(" = ");
            ispisiNovac(trosak);
            printf("\n");

        }
    }
    if(nadjeno==0){
        printf("Nema zapisa za ovaj oglas.\n");
        return;
    }

    printf("\nUKUPNO za oglas:\n");
    printf("Prikazi: %d, Klikovi: %d, Kupovine: %d\n", ukupnoPrikazi, ukupnoKlikovi, ukupnoKupovine);
    printf("Ukupan trosak:");
    ispisiNovac(ukupnoTrosak);
    printf("\nUkupan prihod:");
    ispisiNovac(ukupnoPrihod);
    printf("\nRazlika prihod-trosak:");
    ispisiNovac(ukupnoPrihod-ukupnoTrosak);
    printf("\nPreostali limit:");
    ispisiNovac(oglas->limit-ukupnoTrosak);
    printf("\n");

    if(ukupnoPrikazi>0){
        long stopa=((long)ukupnoKlikovi *10000)/ukupnoPrikazi;
        printf("Stopa klikova(ukupno klikovi/prikazi):%ld.%02ld %%\n",stopa /100,stopa%100);   
    }else{
        printf("Stopa klikova:nema podataka\n");
    }

    if (ukupnoKupovine > 0) {
        printf("Trosak po kupovini: ");
        ispisiNovac(ukupnoTrosak / ukupnoKupovine);
        printf("\n");
    } else {
        printf("Trosak po kupovini: nema kupovina.\n");
    }

}

static void pregledIzvjestaj(Podaci *podaci){
    int i,j;
    int brojKampanja= podaci->kampanje.broj;
    int brojOglasa=podaci->oglasi.broj;

    printf("\n===Pregled kampanja i oglasa===\n");
    if(brojKampanja==0){
        printf("Nema kampanja.\n");
        return;
    }

    for(i=0;i<brojKampanja;i++){
        Kampanja *kmp=&podaci->kampanje.niz[i];
        long trosakKampanje=0;

        printf("\nKampanja %d: %s (ugovor %d, budzet: ", kmp->id, kmp->naziv, kmp->ugovorId);
        ispisiNovac(kmp->budzet);
        printf(")\n");


        for(j=0;j<brojOglasa;j++){
            Oglas *o=&podaci->oglasi.niz[j];
            if(o->kampanjaId ==kmp->id){
                long trosak=trosakOglasa(podaci,o->id);
                trosakKampanje +=trosak;
                printf("  Oglas %d (%s), kanal %d, limit ", o->id, o->naslov, o->sifraKanala);
                ispisiNovac(o->limit);
                printf(", potroseno ");
                ispisiNovac(trosak);
                printf(", preostalo ");
                ispisiNovac(o->limit - trosak);
                printf("\n");
            }
        }
         printf(" UKUPAN TROSAK KAMPANJE: ");
         ispisiNovac(trosakKampanje);
         printf("\n");
    }
}

static void rangiranjeKanala(Podaci *podaci){
    int maxKanala = 100;
    int *sifre;
    long *troskovi;
    int *kupovine;
    int brojKanala = 0;
    int brojOglasa = podaci->oglasi.broj;
    int brojUcinaka = podaci->ucinci.broj;
    int i, j, k;

    if(brojOglasa==0){
        printf("Nema oglasa za rangiranje.\n");
        return;
    }

    sifre=(int*)malloc(maxKanala*sizeof(int));
    troskovi=(long*)malloc(maxKanala *sizeof(long));
    kupovine=(int*)malloc(maxKanala *sizeof(int));
    if(sifre == NULL || troskovi == NULL || kupovine == NULL){
        printf("Greska:nema dovoljno memorije.\n");
        free(sifre);
        free(troskovi);
        free(kupovine);
        return;  
    }
    for(k=0;k<maxKanala;k++){
        sifre[k]=0;
        troskovi[k]=0;
        kupovine[k]=0;
    }
    for(i=0;i<brojOglasa;i++){
        Oglas *o=&podaci->oglasi.niz[i];
        int indeks=-1;
        for(k=0;k<brojKanala;k++){
            if(sifre[k]==o->sifraKanala){
                indeks=k;
                break;
            }
        }

        if (indeks == -1) {
            if (brojKanala >= maxKanala) continue;
            indeks = brojKanala;
            sifre[indeks] = o->sifraKanala;
            brojKanala++;
        }

        for (j = 0; j < brojUcinaka; j++) {
            if (podaci->ucinci.niz[j].oglasId == o->id) {
                troskovi[indeks] += (long)podaci->ucinci.niz[j].klikovi * o->cijenaKlika;
                kupovine[indeks] += podaci->ucinci.niz[j].kupovine;
            }
        }
    }

     for(i=0;i<brojKanala-1;i++){
        for(j=0;j<brojKanala-1-i;j++){
            int zamijeni=0;
            int aIma=kupovine[j]>0;
            int bIma=kupovine[j+1]>0;

            if(aIma && bIma){
                long ta=troskovi[j]/kupovine[j];
                long tb=troskovi[j+1]/kupovine[j+1];
                if(ta>tb)zamijeni=1;
                else if(ta==tb && kupovine[j]<kupovine[j+1])zamijeni=1;
            }else if(!aIma && bIma){
                zamijeni=1;
            }
            if(zamijeni==1){
                int ts=sifre[j];
                long tt=troskovi[j];
                int tk=kupovine[j];
                sifre[j]=sifre[j+1];
                troskovi[j]=troskovi[j+1];
                kupovine[j]=kupovine[j+1];
                sifre[j+1]=ts;
                troskovi[j+1]=tt;
                kupovine[j+1]=tk;

            }

        }
     }

     printf("\n=== Rangiranje kanala po trosku po kupovini ===\n");
    printf("Kanali sa kupovinama:\n");
    for (k = 0; k < brojKanala; k++) {
        if (kupovine[k] > 0) {
            printf("- Kanal %d (%s): trosak ", sifre[k], nazivKanala(podaci, sifre[k]));
            ispisiNovac(troskovi[k]);
            printf(", kupovine %d, trosak po kupovini ", kupovine[k]);
            ispisiNovac(troskovi[k] / kupovine[k]);
            printf("\n");
        }
    }
    printf("\nKanali bez kupovina (odvojeno):\n");
    for (k = 0; k < brojKanala; k++) {
        if (kupovine[k] == 0) {
            printf("- Kanal %d (%s): trosak ", sifre[k], nazivKanala(podaci, sifre[k]));
            ispisiNovac(troskovi[k]);
            printf(", kupovine 0, trosak po kupovini: N/A\n");
        }
    }

    free(sifre);
    free(troskovi);
    free(kupovine);  
}

static Datum sljedeciDan(Datum d){
    Datum novi=d;
    novi.dan++;

    if(!datumIspravan(novi)){
        novi.dan=1;
        novi.mjesec++;
        if(novi.mjesec>12){
            novi.mjesec=1;
            novi.godina++;
        }
    }
    return novi;
}

static void matricaPotrosnje(Podaci *podaci) {
    Datum od, doDatuma, tmp;
    int brojDana = 0;
    int brojKanala = 0;
    int maxKanala = 100;
    int *sifre;
    long **matricaTrosak;
    long **matricaKupovine;
    int **imaZapisa;
    int brojOglasa = podaci->oglasi.broj;
    int brojUcinaka = podaci->ucinci.broj;
    int i, k, d, izbor;

    printf("\n=== MATRICA POTROSNJE I REZULTATA ===\n");
    if (!ucitajDatum("Pocetni datum(dd.mm.gggg):", &od) || !datumIspravan(od)) {
        printf("Neispravan datum.\n");
        return;
    }
    if (!ucitajDatum("Krajnji datum(dd.mm.gggg):", &doDatuma) || !datumIspravan(doDatuma)) {
        printf("Neispravan datum.\n");
        return;
    }
    if (uporediDatume(od, doDatuma) > 0) {
        printf("Pocetni datum je poslije krajnjeg.\n");
        return;
    }

    printf("Prikaz: 1 = trosak (KM), 2 = broj kupovina\n");
    if (!ucitajCijeli("Izbor: ", &izbor) || (izbor != 1 && izbor != 2)) {
        printf("Neispravan izbor.\n");
        return;
    }

    tmp = od;
    while (uporediDatume(tmp, doDatuma) <= 0 && brojDana < 31) {
        brojDana++;
        tmp = sljedeciDan(tmp);
    }
    if (brojDana <= 0) {
        printf("Period nema dana.\n");
        return;
    }
    if (uporediDatume(tmp, doDatuma) <= 0) {
        printf("Period je prevelik za matricu (maks 31 dan).\n");
        return;
    }

    sifre = (int *)malloc(maxKanala * sizeof(int));
    if (sifre == NULL) {
        printf("Greska memorije.\n");
        return;
    }

    /* skupi kanale iz oglasa */
    for (i = 0; i < brojOglasa; i++) {
        int s = podaci->oglasi.niz[i].sifraKanala;
        int postoji = 0;

        for (k = 0; k < brojKanala; k++) {
            if (sifre[k] == s) {
                postoji = 1;
                break;
            }
        }

        if (postoji == 0 && brojKanala < maxKanala) {
            sifre[brojKanala++] = s;
        }
    }

    if (brojKanala == 0) {
        printf("Nema kanala/oglasa za matricu.\n");
        free(sifre);
        return;
    }

    matricaTrosak = (long **)malloc(brojKanala * sizeof(long *));
    matricaKupovine = (long **)malloc(brojKanala * sizeof(long *));
    imaZapisa = (int **)malloc(brojKanala * sizeof(int *));
    if (matricaTrosak == NULL || matricaKupovine == NULL || imaZapisa == NULL) {
        printf("Greska memorije.\n");
        free(sifre);
        free(matricaTrosak);
        free(matricaKupovine);
        free(imaZapisa);
        return;
    }

    for (k = 0; k < brojKanala; k++) {
        matricaTrosak[k] = (long *)calloc(brojDana, sizeof(long));
        matricaKupovine[k] = (long *)calloc(brojDana, sizeof(long));
        imaZapisa[k] = (int *)calloc(brojDana, sizeof(int));
        if (matricaTrosak[k] == NULL || matricaKupovine[k] == NULL || imaZapisa[k] == NULL) {
            printf("Greska memorije.\n");
            return;
        }
    }

    /* popuni matricu */
    for (i = 0; i < brojUcinaka; i++) {
        Ucinak *u = &podaci->ucinci.niz[i];
        Oglas *o = nadjiOglas(&podaci->oglasi, u->oglasId);
        int red = -1;
        int kolona = 0;

        if (o == NULL) continue;
        if (!datumUPeriodu(u->datum, od, doDatuma)) continue;

        for (k = 0; k < brojKanala; k++) {
            if (sifre[k] == o->sifraKanala) {
                red = k;
                break;
            }
        }
        if (red == -1) continue;

        tmp = od;
        kolona = 0;
        while (uporediDatume(tmp, u->datum) < 0 && kolona < brojDana - 1) {
            tmp = sljedeciDan(tmp);
            kolona++;
        }

        matricaTrosak[red][kolona] += (long)u->klikovi * o->cijenaKlika;
        matricaKupovine[red][kolona] += u->kupovine;
        imaZapisa[red][kolona] = 1;
    }

    printf("\nMatrica(%s)\n", izbor == 1 ? "trosak" : "kupovine");
    printf("'-' = nema zapisa, '0' = unesen je 0\n\n");

    for (k = 0; k < brojKanala; k++) {
        tmp = od;
        printf("Kanal %d(%s):\n", sifre[k], nazivKanala(podaci, sifre[k]));
        for (d = 0; d < brojDana; d++) {
            printf("  ");
            ispisiDatum(tmp);
            printf(" -> ");
            if (imaZapisa[k][d] == 0) {
                printf("-\n");
            } else if (izbor == 1) {
                ispisiNovac(matricaTrosak[k][d]);
                printf("\n");
            } else {
                printf("%ld\n", matricaKupovine[k][d]);
            }
            tmp = sljedeciDan(tmp);
        }
    }

    for (k = 0; k < brojKanala; k++) {
        free(matricaTrosak[k]);
        free(matricaKupovine[k]);
        free(imaZapisa[k]);
    }
    free(matricaTrosak);
    free(matricaKupovine);
    free(imaZapisa);
    free(sifre);
}

void zbirniIzvjestaj(Podaci *podaci){
    int izbor= -1;

    do{
        printf("\n=== ZBIRNI IZVJESTAJ ===\n");
        printf("1. Pregled kampanja i oglasa\n");
        printf("2. Detalj oglasa (obracun po danima)\n");
        printf("3. Rangiranje kanala po trosku po kupovini\n");
        printf("4. Matrica potrosnje i rezultata\n");
        printf("0. Nazad\n");

        if(!ucitajCijeli("Izbor:",&izbor)){
            printf("Neispravan unos.\n"),
            izbor=-1;
            continue; 
        }

        switch(izbor){
            case 1:
                pregledIzvjestaj(podaci);
                break;
            case 2:
                detaljOglasaIzvjestaj(podaci);
                break;
            case 3:
                rangiranjeKanala(podaci);
                break;
            case 4:
                matricaPotrosnje(podaci);
                break;
            case 0:
                /*nazad*/
                break;
            default:
                printf("Nepostojeca opcija.\n");
                break;
            
        }

    }while(izbor!=0);
}








