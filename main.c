#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "raport.h"

#include "struktury.h"
#include "stale.h"

void PorownajParametry(FILE * plik, Kociol * k, time_t czas, Zdarzenie * zdarzenia, int * liczba){
    int roznica = k->danystan.parametry ^ k->stanpop.parametry;
    for(int i =0; i<LICZBA_PARAM;i++){
        // i ktory parametr teraz sprawdzamy
        if(!((roznica >>i) & 1)) continue; // jezeli bit sie nie zmienil, przechodzimy do kolejnego
        int poczatek = (k->danystan.parametry>>i) & 1;
        if(poczatek){ // liczymy tylko wystapienia (0 -> 1), nie liczymy powrotow
            k->licznikZmian[i]++;
        }
        // zapis zmian do tablicy struktur
        // kezeli nie przkosczylismy zakrsu pamieci tablicy struktur przewowujacej zdarzenia
        if(*liczba < MAX_ZDARZEN){
            zdarzenia[*liczba].kociol = k->id;
            zdarzenia[*liczba].typ = i;
            zdarzenia[*liczba].poczatek = poczatek;
            zdarzenia[*liczba].czas = czas;
            // inkrementujemy liczba o 1 co oznacza ze zwiekszyla sie liczba zdarzen o 1
            (*liczba)++;
        }
        // zapis do pliku tekstowego
        ZapiszZdarzenie(plik,k,i,poczatek,czas);
    }
}

unsigned int Srednia(unsigned int *tab){
    return (unsigned int)((tab[0]+tab[1]+tab[2])/3);
}

void InicjalizujKociol(Kociol * k, int id, int przesuniecie, int typTemp, int typPress){
    k->id = id;
    k->przesuniecie = przesuniecie;
    k->typTemp = typTemp;
    k->typPress = typPress;
    k->Temp = 0;
    k->Press = 0;
    k->MaxTemp = 3000;   // limity zabezpieczen -> maksymalna temperatura i cisninie
    k->MaxPress = 3000;
    k->MinT = 4095;      // min startuje od 0 bo karzdy pomiar temperatuy jest < 4095;
    k->MinP = 4095;
    k->MaxT = 0;         // max startuje od 0 bo karzdy pomiar temperatuy jest > 0;
    k->MaxP = 0;
    k->SumaT = 0; // suma do policznia sredniej tempertury
    k->SumaP = 0; // suma do policzenia sredniego cisnienia

    // ustawiamy licznikZmain wszedzie na 0
    for(int i = 0; i < LICZBA_PARAM; i++){
        k->licznikZmian[i] = 0;
    }
    // stawiamy poczatkowe paramety jako wszystkie wylaczone
    k->danystan.parametry = 0;
    k->stanpop.parametry = 0;
}

// najmniejsza i najwieksza wartosc, ktora wystapila w procesie + suma do sredniej
void Aktualizuj(Kociol * k){
    if(k->Temp > k->MaxT) k->MaxT = k->Temp;
    if(k->Temp < k->MinT) k->MinT = k->Temp;
    if(k->Press > k->MaxP) k->MaxP = k->Press;
    if(k->Press < k->MinP) k->MinP= k->Press;
    k->SumaT += k->Temp;
    k->SumaP += k->Press;
}

// Funkcja ksztaltu sygnalu: x z zakresu 0..xmax -> wartosc z zakresu ymin..ymax
unsigned int Sygnal(int typ, int x, int xmax, unsigned int ymin, unsigned int ymax){
    double t = (double)x / xmax;   // 0.0 ... 1.0
    double f;                      // ksztalt: 0.0 ... 1.0
    if(typ == SYG_LINIOWY){
        f = t;
    }
    else if(typ == SYG_KWADRATOWY){
        f = t * t;
    }
    else if(typ == SYG_HIPERBOLICZNY){
        f = t * (1.0 + HIPERB_B) / (HIPERB_B + t);
    }
    else{ // SYG_NASYCENIE - parabola odwrocona
        f = 1.0 - (1.0 - t) * (1.0 - t);
    }
    return (unsigned int)(ymin + (ymax - ymin) * f);
}

// Sygnaly awarii i czujniki 0/1 - osobno od normalnej pracy
void GenerujAwarie(int i, Stan * danystan, Kociol * k){
    int t = i % CYKL;      // czas w cyklu
    int cykl = i / CYKL;   // numer cyklu
    int s;

    // 1. obecnosc w niedozwolonym polu: kociol 1 - raz, 2 - dwa razy, 3 - trzy razy na cykl
    for(int w = 0; w < k->id; w++){
        s = 60 + w*150 + k->id*17 + cykl*11;
        if(t >= s && t < s + 6 + 2*k->id)
            danystan->parametry |= 1 << POCZ_OBECNOSC;
    }

    // 2. klapa otwarta w trakcie pracy: kociol 1 w kazdym cyklu, 2 co drugi, 3 co trzeci
    if(cykl % k->id == 0){
        s = k->przesuniecie + 120 + k->id*25;
        if(t >= s && t < s + 10)
            danystan->parametry |= 1 << POCZ_KLAPA;
    }

    // 3. przegrzanie przy wylaczonym procesie (kazdy kociol w innym cyklu)
    if(cykl == k->id && t >= 500 && t < 520)
        danystan->Temp = k->MaxTemp + 300;

    // 4. nadcisnienie przy wylaczonym procesie (kazdy kociol w innym cyklu)
    if(cykl == k->id + 2 && t >= 540 && t < 560)
        danystan->Press = k->MaxPress + 300;

    // 5. zawor bezpieczenstwa otwiera sie przy duzym cisnieniu
    if(danystan->Press > k->MaxPress + 200)
        danystan->parametry |= 1 << POCZ_ZAWOR;
}

// Normalna praca kotla: 400 probek od startu = 2 okresy (100 grzania + 100 stygniecia)
void Generacja(int i, Stan * danystan, Kociol * danyKociol){
    int t = i%CYKL; //czas w cyklu
    int start = danyKociol->przesuniecie;
    int u = t - start;
    danystan->nrprobki = i;
    danystan->parametry =0;
    danystan->Temp = 500;
    danystan->Press = 400;

    if(u >= 0 && u<400){
        int p = u%200;
        int x = p<100 ? p : 200 - p;   // 0 -> 100 -> 0
        danystan->Temp = Sygnal(danyKociol->typTemp, x, 100, 500, 3500);
        danystan->Press = Sygnal(danyKociol->typPress, x, 100, 400, 3500);
        danystan->parametry |= 1<<POCZ_PROCESU;
        if(p<100){
            danystan->parametry |= 1<<POCZ_GRZALKI;
        }
    }
    GenerujAwarie(i, danystan, danyKociol);
}

// szum +-51 (2,5% srodka zakresu 2048), wynik w zakresie 0..4094
void GenerujSzum(unsigned int * wartosc){
    int w = (int)(*wartosc) + rand() % (2*SZUM + 1) - SZUM;
    if(w < 0) w = 0;
    if(w > 4094) w = 4094;
    *wartosc = (unsigned int)w;
}

void Filtracja(int i,Kociol * k){
    // jezeli nie istnieja 3 ostatnie probki to tworzymy je z danej jako 3 identyczne
    if (i == 0) {
        for (int j = 0; j < 3; j++) {
            k->tabTemp[j] = k->danystan.Temp;
            k->tabPress[j] = k->danystan.Press;
        }
    }
    k->tabTemp[i%3] = k->danystan.Temp;
    k->tabPress[i%3] = k->danystan.Press;
    k->Temp = k->danystan.Temp = Srednia(k->tabTemp);
    k->Press = k->danystan.Press= Srednia(k->tabPress);
}

// alarm wlacza sie powyzej limitu, wylacza dopiero HISTEREZA ponizej limitu
void UstawAlarmy(Kociol * k){
    unsigned int progT = k->MaxTemp;
    unsigned int progP = k->MaxPress;
    if((k->stanpop.parametry >> POCZ_ALARM_TEMP) & 1) progT -= HISTEREZA;
    if((k->stanpop.parametry >> POCZ_ALARM_PRESS) & 1) progP -= HISTEREZA;
    if(k->Temp > progT) k->danystan.parametry |= 1 << POCZ_ALARM_TEMP;
    if(k->Press > progP) k->danystan.parametry |= 1 << POCZ_ALARM_PRESS;
}

int main()
{
    // inicjalizacja ziarna do losowania
    srand((unsigned int)time(NULL));
    //tawlica struktur
    Kociol kotly[LICZBA_KOTL];
    // tworzeniue tablicy strktur przechowujacej zdarzenia
    Zdarzenie zdarzenia[MAX_ZDARZEN];
    int liczba = 0; // przechowuje informacje o liczbie zdarzen

    // kociol, id, przesuniecie startu, rodzaj sygnalu temperatury, rodzaj sygnalu cisnienia
    InicjalizujKociol(&kotly[0], 1,  0, SYG_LINIOWY,       SYG_KWADRATOWY);
    InicjalizujKociol(&kotly[1], 2, 20, SYG_HIPERBOLICZNY, SYG_LINIOWY);
    InicjalizujKociol(&kotly[2], 3, 40, SYG_KWADRATOWY,    SYG_NASYCENIE);

    FILE * plik = fopen("zdarzenia.txt","w");
    FILE * dane = fopen("danewygenerowane.txt","w");
    if(!plik || !dane){
        printf("Problem z plikiem wyjsciowym");
        return 1;
    }
    time_t start = time(NULL); // czas startu
    ZapiszPoczatek(plik,start); // zapisujemy naglowek roprtu
    fprintf(dane,"Kociol | Temp: bez szumu / z szumem / po filtracji | Press: bez szumu / z szumem / po filtracji | proces grzalki alarmT alarmP\n");
    printf("Kociol | Temp: bez szumu / z szumem / po filtracji | Press: bez szumu / z szumem / po filtracji\n");


    //glowna petla programu - przechodzimy genrujemy dane dla danej liczby probek
    for(int i =0;i<SAMPLES;i++){
        fprintf(dane,"Probka: %d | Czas: ",i);
        ZapiszCzas(dane,start+i);
        fprintf(dane,"\n");
        if(i >= PROBKA_OD && i < PROBKA_OD + PROBKA_ILE) printf("Probka: %d\n",i);

        for(int j =0; j<LICZBA_KOTL;j++){
            Kociol *k = &kotly[j];

            Generacja(i, &k->danystan, k);
            Stan bezszumu = k->danystan;

            GenerujSzum(&k->danystan.Temp);
            GenerujSzum(&k->danystan.Press);
            Stan zszumem = k->danystan;

            Filtracja(i,k);
            UstawAlarmy(k);
            // wypisujemy iles porubek od danej probki
            if(i >= PROBKA_OD && i < PROBKA_OD + PROBKA_ILE){
                printf("%d| %u / %u / %u | %u / %u / %u |\n",k->id,bezszumu.Temp,zszumem.Temp,k->Temp,bezszumu.Press,zszumem.Press, k->Press);
            }
            //zapisujemy dane wygenerowane do pliku txt
            fprintf(dane,"%d| %u / %u / %u | %u / %u / %u | %d %d %d %d\n",k->id,bezszumu.Temp,zszumem.Temp,k->Temp,bezszumu.Press,zszumem.Press, k->Press,
                    (k->danystan.parametry >> POCZ_PROCESU) & 1, (k->danystan.parametry >> POCZ_GRZALKI) & 1,
                    (k->danystan.parametry >> POCZ_ALARM_TEMP) & 1, (k->danystan.parametry >> POCZ_ALARM_PRESS) & 1);
                    // kostrukcja: (k->danystan >> n ) & 1 pozawala na uzyskanie czy wartosc bitu to 0/1

            PorownajParametry(plik, k, start + i, zdarzenia, &liczba);
            Aktualizuj(k);
            k->stanpop = k->danystan;   // zapamietujemy stan na nastepny obieg
        }
    }
    // zapisujemy koniec raportu
    ZapiszKoniec(plik, kotly, start + SAMPLES - 1, zdarzenia, liczba);
    // zamykamy pliki
    fclose(plik);
    fclose(dane);

    printf("\nZapisano %d zdarzen do pliku zdarzenia.txt\n", liczba);
    return 0;
}
