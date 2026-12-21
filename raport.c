#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "raport.h"
#include "struktury.h"
#include "stale.h"

const char *Nazwy[] = {"Proces","Grzalki","Obecnosc w strefie","Zawor bezpieczenstwa","Klapa kotla","Przekroczona temperatura","Przekroczone cisnienie"};

void ZapiszCzas(FILE * plik, time_t czas){
    char buff[32];
    strftime(buff,sizeof buff,"%Y-%m-%d %H:%M:%S",localtime(&czas));
    fprintf(plik,"%s", buff);
}

void ZapiszPoczatek(FILE * plik, time_t start){
    fprintf(plik, "Monitorowanie procesu wytwarzania pary technologicznej\n");
    fprintf(plik, "Dane zbierane dla %d kotlow\n",LICZBA_KOTL);
    fprintf(plik,"Start: ");
    ZapiszCzas(plik,start);
    fprintf(plik,"\n\n");
}

void ZapiszZdarzenie(FILE * plik, Kociol * k,int typ, int poczatek, time_t czas){
    int alarm = ((k->danystan.parametry >> POCZ_ALARM_TEMP) & 1) || ((k->danystan.parametry >> POCZ_ALARM_PRESS) & 1);

    ZapiszCzas(plik,czas); // zapisujemy o ktorej godzinie doszlo do zmiany
    fprintf(plik," | Kociol %d | %s: ", k->id, Nazwy[typ]);
    if(typ == POCZ_PROCESU || typ == POCZ_GRZALKI){
        if(poczatek){
            fprintf(plik,"%s","WYL -> ZAL");
        }
        else{
            fprintf(plik,"%s","ZAL -> WYL");
        }
    }
    else{
        if(poczatek){
            fprintf(plik,"%s","OK -> AWARIA");
        }
        else{
            fprintf(plik,"%s","AWARIA -> OK");
        }
    }

    // sytuacje nietypowe - dopisek przy zdarzeniu
    if(poczatek && (typ == POCZ_ALARM_TEMP || typ == POCZ_ALARM_PRESS)){
        if(!((k->danystan.parametry >> POCZ_PROCESU) & 1))
            fprintf(plik," (UWAGA: proces wylaczony)");
        else if(!((k->danystan.parametry >> POCZ_GRZALKI) & 1))
            fprintf(plik," (UWAGA: grzalki wylaczone)");
    }
    if(!poczatek && typ == POCZ_GRZALKI && alarm)
        fprintf(plik," (UWAGA: grzalki wylaczone przy przekroczonym limicie)");

    fprintf(plik,"\n");
}

void ZapiszKoniec(FILE * plik, Kociol * kotly, time_t koniec, Zdarzenie * zdarzenia, int liczba){
    int ile[LICZBA_PARAM][LICZBA_KOTL] = {{0}};   // [typ zdarzenia][kociol]
    int bledyKociola[LICZBA_KOTL] = {0};
    int kolejnosc[LICZBA_KOTL];
    int suma = 0;
    int a, b, tmp, razem;

    // liczymy zdarzenia z tablicy struktur (tylko poczatki awarii)
    for(int i = 0; i < liczba; i++){
        if(zdarzenia[i].poczatek == 1)
            ile[zdarzenia[i].typ][zdarzenia[i].kociol - 1]++;
    }

    fprintf(plik,"\n=== PODSUMOWANIE KOTLOW ===\n");
    for(int k = 0; k < LICZBA_KOTL; k++){
        Kociol *x = &kotly[k];
        for(int i = POCZ_OBECNOSC; i < LICZBA_PARAM; i++){
            bledyKociola[k] += ile[i][k];
        }
        suma += bledyKociola[k];
        fprintf(plik,"Kociol %d | uruchomien: %d | zalaczen grzalek: %d | bledow: %d\n",
                x->id, x->licznikZmian[POCZ_PROCESU], x->licznikZmian[POCZ_GRZALKI], bledyKociola[k]);
        fprintf(plik,"  Temp  min: %u | srednia: %lu | max: %u\n", x->MinT, x->SumaT / SAMPLES, x->MaxT);
        fprintf(plik,"  Press min: %u | srednia: %lu | max: %u\n", x->MinP, x->SumaP / SAMPLES, x->MaxP);
    }

    fprintf(plik,"\nZakonczenie procesu: ");
    ZapiszCzas(plik, koniec);
    fprintf(plik,"\n");

    fprintf(plik,"\n=== PODSUMOWANIE ZBIORCZE ===\n");
    fprintf(plik,"Wszystkich zdarzen awaryjnych: %d\n", suma);

    // kotly od najwiekszej liczby bledow
    for(int k = 0; k < LICZBA_KOTL; k++) kolejnosc[k] = k;
    for(a = 0; a < LICZBA_KOTL - 1; a++){
        for(b = 0; b < LICZBA_KOTL - 1 - a; b++){
            if(bledyKociola[kolejnosc[b]] < bledyKociola[kolejnosc[b+1]]){
                tmp = kolejnosc[b]; kolejnosc[b] = kolejnosc[b+1]; kolejnosc[b+1] = tmp;
            }
        }
    }
    fprintf(plik,"Kotly wg liczby wszystkich zdarzen (malejaco):");
    for(int k = 0; k < LICZBA_KOTL; k++)
        fprintf(plik," K%d=%d", kotly[kolejnosc[k]].id, bledyKociola[kolejnosc[k]]);
    fprintf(plik,"\n\nZdarzenia wg typu:\n");

    // dla kazdego typu awarii osobny ranking kotlow
    for(int i = POCZ_OBECNOSC; i < LICZBA_PARAM; i++){
        razem = 0;
        for(int k = 0; k < LICZBA_KOTL; k++){
            kolejnosc[k] = k;
            razem += ile[i][k];
        }
        for(a = 0; a < LICZBA_KOTL - 1; a++){
            for(b = 0; b < LICZBA_KOTL - 1 - a; b++){
                if(ile[i][kolejnosc[b]] < ile[i][kolejnosc[b+1]]){
                    tmp = kolejnosc[b]; kolejnosc[b] = kolejnosc[b+1]; kolejnosc[b+1] = tmp;
                }
            }
        }
        fprintf(plik,"%s (razem %d):", Nazwy[i], razem);
        for(int k = 0; k < LICZBA_KOTL; k++)
            fprintf(plik," K%d=%d", kotly[kolejnosc[k]].id, ile[i][kolejnosc[k]]);
        fprintf(plik,"\n");
    }
}
