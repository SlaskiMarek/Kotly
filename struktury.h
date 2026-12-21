#ifndef STRUKTURY_H
#define STRUKTURY_H
#include <time.h>
#include "stale.h"

enum {POCZ_PROCESU, POCZ_GRZALKI, POCZ_OBECNOSC, POCZ_ZAWOR, POCZ_KLAPA, POCZ_ALARM_TEMP, POCZ_ALARM_PRESS};
extern const char *Nazwy[];

typedef struct {
    int kociol;
    int typ;
    int poczatek;     /* 1 = wystapienie, 0 = powrot */
    time_t czas;
} Zdarzenie;

typedef struct {
    int nrprobki;
    int parametry;
    unsigned int Temp;
    unsigned int Press;
} Stan;

typedef struct {
    unsigned int Temp;
    unsigned int MaxTemp;
    unsigned int Press;
    unsigned int MaxPress;
    int licznikZmian[LICZBA_PARAM];   /* liczba zalaczen / wystapien */

    int id;
    int przesuniecie;
    int typTemp;                      /* rodzaj sygnalu temperatury */
    int typPress;                     /* rodzaj sygnalu cisnienia */
    unsigned int tabTemp[3];
    unsigned int tabPress[3];
    Stan danystan;
    Stan stanpop;
    unsigned int MinT, MaxT, MinP, MaxP;   /* najmniejsze i najwieksze wartosci */
    unsigned long SumaT, SumaP;            /* do liczenia sredniej */
} Kociol;

#endif
