#include "klijent.h"

#include <stdio.h>

void meniKlijenti(Podaci *podaci)
{

    char red[100] = "";

    

    (void)podaci;
    printf("\n--- KLIJENTI I UGOVORI ---\n");
    printf("1. Dodaj ugovor\n");
    printf("2. Prikaži sve ugovore\n");
    printf("0. Nazad na glavni meni\n");

    printf("Izbor > ");
    fgets(red,sizeof(red),stdin);
    printf("Upisao si: %s", red);

}
