#ifndef STALE_H
#define STALE_H

#define SAMPLES 3600        /* liczba probek (1 probka = 1 sekunda) */
#define CYKL 600            /* dlugosc jednego cyklu pracy */
#define LICZBA_KOTL 3
#define LICZBA_PARAM 7
#define MAX_ZDARZEN 3600    /* rozmiar tablicy zdarzen */

#define HISTEREZA 150       /* alarm konczy sie o tyle ponizej limitu */
#define SZUM 51             /* 2,5% z 2048 (srodek zakresu 0..4094) */

/* ktore probki wyswietlic na ekranie */
#define PROBKA_OD 0
#define PROBKA_ILE 15

/* rodzaje sygnalu */
#define SYG_LINIOWY 0
#define SYG_KWADRATOWY 1
#define SYG_HIPERBOLICZNY 2
#define SYG_NASYCENIE 3
#define HIPERB_B 0.5        /* "ostrosc" hiperboli */

#endif

