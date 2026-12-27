#include "klijent.h"

#include <stdio.h>
#include <stdlib.h>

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
        printf("\nDodavanje ugovora: još u izradi.\n");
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

