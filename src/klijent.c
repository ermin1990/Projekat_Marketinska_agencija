#include "klijent.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int procitajTekst(const char *poruka, char *text,int duzina){
    printf("%s", poruka);
    if(fgets(text, duzina, stdin) == NULL){
        return 0;
    }
    text[strcspn(text, "\n")] = '\0'; 
    return 1;
}

static void dodajUgovor(Podaci *podaci){
    
    Klijent novi = {0};

    (void)podaci;
    printf("\n--- DODAVANJE UGOVORA ---\n");

    printf("\nNovi tekst");

    

    if(!procitajTekst("Naziv klijenta: ", novi.naziv, sizeof(novi.naziv))){
        return;
    }
        if (!procitajTekst("Kontakt (email ili telefon): ", novi.kontakt, sizeof(novi.kontakt))) {
        return;
    }
    if (!procitajTekst("Djelatnost: ", novi.djelatnost, sizeof(novi.djelatnost))) {
        return;
    }
    if (!procitajTekst("Broj ugovora: ", novi.brojUgovora, sizeof(novi.brojUgovora))) {
        return;
    }
    
    printf("\nUpisano:\n");
    printf("Naziv: %s\n", novi.naziv);
    printf("Kontakt: %s\n", novi.kontakt);
    printf("Djelatnost: %s\n", novi.djelatnost);
    printf("Broj ugovora: %s\n", novi.brojUgovora);
}

void meniKlijenti(Podaci *podaci)
{

    char red[100] = "";

    char *kraj;
    long izbor;

    (void)podaci;

    do{
    printf("\n--- KLIJENTI I UGOVORI ---\n");
    printf("1. Dodaj ugovor\n");
    printf("2. Prikaži sve ugovore\n");
    printf("0. Nazad na glavni meni\n");

    printf("Izbor > ");
    if(fgets(red, sizeof(red), stdin) == NULL){
        return;
    }

    izbor = strtol(red, &kraj, 10);

    if (kraj == red || (*kraj != '\n' && *kraj != '\r'))
    {
        izbor = -1;
    }
    
    switch (izbor) {
    case 1:
        dodajUgovor(podaci);
        break;
    case 2:
        printf("\nPrikaz ugovora: još u izradi.\n");
        break;
    case 0:
        printf("\nVraćam se na glavni meni.\n");
        break;
    default:
        printf("\nTa opcija ne postoji. Unesite 0, 1 ili 2.\n");
        break;
    }
    }while(izbor != 0);
}

