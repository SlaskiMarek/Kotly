#ifndef RAPORT_H
#define RAPORT_H

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "struktury.h"
#include "stale.h"

void ZapiszPoczatek(FILE * plik, time_t start);
void ZapiszCzas(FILE * plik, time_t czas);
void ZapiszZdarzenie(FILE * plik, Kociol * k, int typ, int poczatek, time_t czas);
void ZapiszKoniec(FILE * plik, Kociol * kotly, time_t koniec, Zdarzenie * zdarzenia, int liczba);
#endif

