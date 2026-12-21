# 1. Informacje
tytul: Monitoring zdarzeń w kotłach parowych
autor: Marek Ślaski
numer albumu: 
język: C

**Streszczenie**
Program w języku C symuluje pracę trzech kotłów parowych (temperatura, ciśnienie i czujniki), dodaje do sygnałów szum, filtruje je średnią z 3 próbek, wykrywa awarie i zapisuje zdarzenia do pliku tekstowego oraz do tablicy struktur. Na końcu generuje podsumowanie.

# 1. Opis zagadnienia
W zakładzie przemysłowym kotły podgrzewają wodę i wytwarzają parę. Ze względu na awarie i wymagania bezpieczeństwa zdarzenia na urządzeniach mają być archiwizowane w pliku tekstowym, który może zostać poddany późniejszej analizie.

Każdy kocioł ma informację o:
- stanie procesu (włączony/wyłączony) i stanie grzałek,
- temperaturze wody i ciśnieniu pary
- liczniku każdego typu błędu,
- czujniku obecności w niedozwolonym polu, czujniku zaworu bezpieczeństwa i czujniku klapy kotła.
**Założenia:**
- 1 próbka = 1 sekunda czasu symulowanego, całość to `SAMPLES = 3600` próbek.
- Jeden cykl pracy ma `CYKL = 600` próbek, więc program przechodzi przez 6 pełnych cykli (od stanu wyłączenia do końca).
- Limity zabezpieczeń: temperatura i ciśnienie `3000`.
- Szum: ±51, czyli około 2,5% środka zakresu (2048).

# 2. Zastosowane narzędzia i języki
- CodeBlocks – środowisko programistyczne wykorzystane do napisania, kompilacji i testowania programu.
- Obsidian – edytor tekstu wykorzystany do przygotowania dokumentacji projektu
- Użyte języki programowania: C
- Język Markdown do stworzenia raportu, z rozszerzeniem Mermaid do wygenerowania diagramów zawartych w raporcie

# 3. Cel projektu

---
**Cele projektu:**
1. **Symulacja pracy kotłów** – odwzorowanie przebiegu procesu technologicznego dla trzech niezależnych kotłów, obejmującego rozpoczęcie procesu, podgrzewanie wody, osiągnięcie parametrów roboczych, uwolnienie pary technologicznej oraz schładzanie urządzenia przed rozpoczęciem kolejnego cyklu.
2. **Generowanie parametrów technologicznych** – symulowanie zmian temperatury wody oraz ciśnienia pary za pomocą odpowiednio dobranych funkcji z uwzględnieniem zakłóceń pomiarowych (szumu).
3. **Monitorowanie stanów urządzeń** – generowanie i kontrolowanie parametrów określających stan pracy kotłów, takich jak załączenie procesu, stan grzałek, obecność w niedozwolonym polu, otwarcie klapy kotła oraz otwarcie zaworu bezpieczeństwa.
4. **Filtracja sygnałów pomiarowych** – ograniczenie wpływu zakłóceń pomiarowych poprzez uśrednianie trzech ostatnich pomiarów, obejmujących pomiar aktualny oraz dwa poprzednie.
5. **Wykrywanie i rejestrowanie zdarzeń** – identyfikowanie zmian stanów urządzeń oraz sytuacji nieprawidłowych, w tym przejść pomiędzy stanem poprawnej pracy a awarią i odwrotnie.
6. **Archiwizacja danych** – zapisywanie istotnych zmian parametrów i stanów urządzeń w zbiorczym pliku tekstowym, zawierającym informacje o źródle zdarzenia, jego rodzaju oraz czasie wystąpienia.
7. **Analiza i podsumowanie wyników** – zestawienie zarejestrowanych zdarzeń, uwzględniające ich łączną liczbę, rodzaje, rozkład pomiędzy poszczególnymi kotłami.
# 4. Architektura i struktura programu

---

## 4.1 Podział na pliki

| Plik | Typ | Funkcja |
| --- | --- | --- |
| `main.c` | plik `.c` | generacja i obsługa danych, filtracja, wykrywanie zdarzeń, główna logika i funkcja `main` |
| `raport.c` | plik `.c` | generowanie raportu z występujących zdarzeń: nagłówek, wpisy zdarzeń, podsumowania |
| `raport.h` | plik nagłówkowy | deklaracje funkcji zapisujących raport |
| `struktury.h` | plik nagłówkowy | deklaracja struktur i `enum` używanych w programie |
| `stale.h` | plik nagłówkowy | deklaracja stałych oraz dyrektyw preprocesora wykorzystywanych w pozostałych plikach |

Pliki tworzone przez program:

| Plik                   | Zawartość                                                                                                    |
| ---------------------- | ------------------------------------------------------------------------------------------------------------ |
| `zdarzenia.txt`        | raport z występujących zdarzeń: start, zmiany stanu, awarie i powroty, podsumowania                          |
| `danewygenerowane.txt` | dane o każdej wygenerowanej próbce każda próbka: wartość bez szumu, z szumem, po filtracji i stan parametrów |

## 4.2 Schemat blokowy programu

### Schemat ogólny

```mermaid
flowchart TD
    A(["Start"]) --> B["srand, InicjalizujKociol x3"]
    B --> C["fopen, ZapiszPoczatek"]
    C --> D{"i < SAMPLES ?"}
    D -- nie --> K["ZapiszKoniec, fclose"]
    K --> L(["Koniec"])
    D -- tak --> E{"kolejny kociol ?"}
    E -- "nie (i++)" --> D
    E -- tak --> F["Generacja + GenerujAwarie"]
    F --> G["GenerujSzum"]
    G --> H["Filtracja: srednia z 3 probek"]
    H --> I["UstawAlarmy: progi z histereza"]
    I --> J["PorownajParametry: zapis zmian"]
    J --> J2["MinMaxTP, stanpop = danystan"]
    J2 --> E

```

### Alarm z histerezą
```mermaid
stateDiagram-v2
    [*] --> OK
    OK --> AWARIA : wartosc po filtracji > 3000
    AWARIA --> OK : wartosc po filtracji < 2850
```
### Porównanie stanów (`PorownajParametry`)
```mermaid
flowchart TD
    A["roznica = danystan.parametry XOR stanpop.parametry"] --> B{"kolejny bit i z 7 ?"}
    B -- nie --> Z(["koniec"])
    B -- tak --> C{"bit i zmieniony ?"}
    C -- nie --> B
    C -- tak --> D{"nowa wartosc bitu = 1 ?"}
    D -- tak --> E["licznikZmian[i]++"]
    D -- nie --> F
    E --> F["zapis do tablicy zdarzenia i do pliku"]
    F --> B
```
## 4.3 Struktury
W programie wykorzystano trzy struktury danych: `Zdarzenie`, `Stan` oraz `Kociol`. Ich celem  jest zebrane w uporządkowany sposób informacji dotyczących symulowanych urządzeń, ich aktualnych parametrów oraz wykrywanych zdarzeń.

### Struktura Zdarzenie

Struktura `Zdarzenie` służy do przechowywania informacji o wykrytych zdarzeniach dotyczących poszczególnych kotłów. Zawiera: 

|Pole |Typ |Opis |
|---|---|---|
|`kociol`|`int`|Numer kotła, którego dotyczy zarejestrowane zdarzenie.|
|`typ`|`int`|Identyfikator rodzaju zdarzenia lub błędu.|
|`poczatek`|`int`|Określa charakter zarejestrowanej zmiany: wartość `1` oznacza wystąpienie zdarzenia, natomiast `0` jego ustąpienie.|
|`czas`|`time_t`|Data i godzina wystąpienia zmiany, przechowywana w postaci znacznika czasu.|

Struktura umożliwia przechowywanie zarówno informacji o rozpoczęciu awarii, jak i powrocie urządzenia do poprawnego stanu pracy. Dzięki temu możliwe jest późniejsze odtworzenie przebiegu zdarzeń oraz przygotowanie zbiorczego zestawienia awarii.

### Struktura Stan
Struktura `Stan` przechowuje informacje o stanie kotła w określonym momencie symulacji. Zawiera:

|Pole|Typ|Opis|
| --- | ---| --- |
|`nrprobki`|`int`|Numer aktualnie przetwarzanej próbki pomiarowej.|
|`parametry`|`int`|Zmienna przechowująca informacje o stanach logicznych kotła, zakodowane w postaci bitowej.|
|`Temp`|`unsigned int`|Wartość temperatury wody w kotle.|
|`Press`|`unsigned int`|Wartość ciśnienia pary w kotle.|

Struktura jest wykorzystywana do reprezentowania stanu urządzenia w określonej próbce pomiarowej. Umożliwia również porównywanie kolejnych stanów kotła w celu wykrywania zmian parametrów i występujących nieprawidłowości.
### Struktura Kociol
Struktura `Kociol` reprezentuje pojedynczy kocioł wraz z jego parametrami , limitami oraz danymi wykorzystywanymi podczas filtracji pomiarów oraz informacjami o aktualnym i poprzednim stanie urządzenia.

|Pole|Typ|Opis|
|---|---|---|
|`Temp`|`unsigned int`|Aktualna wartość temperatury.|
|`MaxTemp`|`unsigned int`|Maksymalna dopuszczalna temperatura pracy kotła.|
|`Press`|`unsigned int`|Aktualna wartość ciśnienia.|
|`MaxPress`|`unsigned int`|Maksymalne dopuszczalne ciśnienie pracy kotła.|
|`licznikZmian[LICZBA_PARAM]`|`int`|Tablica przechowująca liczbę zarejestrowanych zmian lub wystąpień poszczególnych parametrów i zdarzeń.|
|`id`|`int`|Identyfikator kotła umożliwiający rozróżnienie poszczególnych urządzeń.|
|`przesuniecie`|`int`|Wartość przesunięcia wykorzystywana przy generowaniu danych dla danego kotła.|
|`typTemp`|`int`|Rodzaj funkcji generującej sygnał temperatury.|
|`typPress`|`int`|Rodzaj funkcji generującej sygnał ciśnienia.|
|`tabTemp[3]`|`unsigned int`|Tablica przechowująca trzy ostatnie pomiary temperatury.|
|`tabPress[3]`|`unsigned int`|Tablica przechowująca trzy ostatnie pomiary ciśnienia.|
|`danystan`|`Stan`|Struktura zawierająca aktualny stan kotła, w tym numer próbki, parametry logiczne, temperaturę i ciśnienie.|
|`stanpop`|`Stan`|Struktura przechowująca poprzedni stan kotła, wykorzystywana do porównywania kolejnych pomiarów i wykrywania zmian.|
|`MinT`|`unsigned int`|Minimalna wartość temperatury, która wystąpiła w trakcie pracy kotła.|
|`MaxT`|`unsigned int`|Maksymalna wartość temperatury, która wystąpiła w trakcie pracy kotła.|
|`MinP`|`unsigned int`|Minimalna wartość ciśnienia, która wystąpiła w trakcie pracy kotła.|
|`MaxP`|`unsigned int`|Maksymalna wartość ciśnienia, która wystąpiła w trakcie pracy kotła.|
|`SumaT`, `SumaP`|`unsigned long`|Sumy pomiarów temperatury i ciśnienia, na podstawie których liczone są wartości średnie.|

Struktura `Kociol` stanowi podstawowy element modelu symulacyjnego. Każdy z modelowanych kotłów jest osobną instancją tej struktury, dzięki czemu możliwe jest niezależne przechowywanie jego parametrów i historii zmian.

Zastosowanie tablic `tabTemp` oraz `tabPress` pozwala na uśrednianie z trzech ostatnich pomiarów, co zmniejsza wpływ szumu. Z kolei `danystan` i `stanpop` umożliwiają porównywanie aktualnych i poprzednich wartości parametrów, co pozwala wykrywać zmiany stanów oraz przekroczeń limitów temperatury i ciśnienia.

Zmienne `MinT`, `MaxT`, `MinP` i `MaxP` przechowują informacje o minimalnych i maksymalnych wartościach temperatury i ciśnienia, które wystąpiły podczas pracy danego kotła.
Inicjalizacja min/max

`MinT` i `MinP` startują od 4095 (więcej niż każdy możliwy pomiar), a `MaxT` i `MaxP` od 0. Dzięki temu już pierwszy pomiar poprawnie ustawia wartości graniczne.

### Kod struktur i kodowanie parametrów
```c
#ifndef STRUKTURY_H
#define STRUKTURY_H
#include <time.h>
#include "stale.h"

enum {POCZ_PROCESU, POCZ_GRZALKI, POCZ_OBECNOSC, POCZ_ZAWOR, POCZ_KLAPA, POCZ_ALARM_TEMP, POCZ_ALARM_PRESS};

extern const char *Nazwy[];

typedef struct {
    int kociol;
    int typ;
    int poczatek;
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
    int licznikZmian[LICZBA_PARAM];

    int id;
    int przesuniecie;
    int typTemp;                      
    int typPress;                     
    unsigned int tabTemp[3];
    unsigned int tabPress[3];
    Stan danystan;
    Stan stanpop;
    unsigned int MinT, MaxT, MinP, MaxP;   
    unsigned long SumaT, SumaP;            
} Kociol;
#endif

```

Parametry kotła, które przyjmują wyłącznie dwa stany, zapisane są jako bity w polu `parametry`. Numer bitu odpowiada wartości z `enum` i jednocześnie indeksowi w tablicy `licznikZmian`:

| Bit / indeks | Nazwa w `enum` | Znaczenie |
|---|---|---|
| 0 | `POCZ_PROCESU` | proces włączony |
| 1 | `POCZ_GRZALKI` | grzałki włączone |
| 2 | `POCZ_OBECNOSC` | obecność w niedozwolonym polu |
| 3 | `POCZ_ZAWOR` | zawór bezpieczeństwa otwarty |
| 4 | `POCZ_KLAPA` | klapa kotła otwarta |
| 5 | `POCZ_ALARM_TEMP` | przekroczona temperatura |
| 6 | `POCZ_ALARM_PRESS` | przekroczone ciśnienie |

Dodatkowo w funkcji `main` utworzono tablicę `Zdarzenie zdarzenia[MAX_ZDARZEN]` oraz licznik `liczba`, w których gromadzone są wszystkie wykryte zdarzenia. Na ich podstawie liczone jest podsumowanie zbiorcze.

### Stałe z pliku `stale.h`

| Stała | Wartość | Znaczenie |
|---|---|---|
| `SAMPLES` | 3600 | liczba próbek (1 próbka = 1 sekunda) |
| `CYKL` | 600 | długość jednego cyklu pracy w próbkach |
| `LICZBA_KOTL` | 3 | liczba kotłów |
| `LICZBA_PARAM` | 7 | liczba parametrów dwustanowych |
| `MAX_ZDARZEN` | 36000 | rozmiar tablicy zdarzeń |
| `HISTEREZA` | 150 | o ile poniżej limitu kończy się alarm |
| `SZUM` | 51 | amplituda szumu (2,5% środka zakresu 2048) |
| `PROBKA_OD`, `PROBKA_ILE` | 0, 15 | które próbki wyświetlić na ekranie |
| `SYG_LINIOWY`, `SYG_KWADRATOWY`, `SYG_HIPERBOLICZNY`, `SYG_NASYCENIE` | 0..3 | rodzaje sygnału |
| `HIPERB_B` | 0,5 | parametr hiperboli |
## 4.4 Szczegółowe omówienie algorytmów i funkcji
### 4.4.1 Modelowanie sygnałów i normalna praca kotła
Funkcja `Sygnal` przelicza argument $x \in \langle 0, x_{max}\rangle$ na wartość z zakresu $\langle y_{min}, y_{max}\rangle$:
$$y = y_{min} + (y_{max}-y_{min})\cdot f(t), \qquad t = \frac{x}{x_{max}}$$

| Stała | Kształt $f(t)$ |
|---|---|
| `SYG_LINIOWY` | $t$ |
| `SYG_KWADRATOWY` | $t^2$ |
| `SYG_HIPERBOLICZNY` | $\dfrac{t\,(1+b)}{b+t}$, gdzie $b=0{,}5$ |
| `SYG_NASYCENIE` | $1-(1-t)^2$ (odwrócona parabola) |

```c

unsigned int Sygnal(int typ, int x, int xmax, unsigned int ymin, unsigned int ymax){
    double t = (double)x / xmax;   // 0.0 ... 1.0
    double f;                      // ksztalt: 0.0 ... 1.0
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
```
Każdy kocioł ma inną parę funkcji i inne opóźnienie startu, dzięki czemu alarmy nie pojawiają się w tych samych chwilach:

| Kocioł | Opóźnienie startu | Temperatura | Ciśnienie |
|---|---|---|---|
| 1 | 0 | liniowa | kwadratowa |
| 2 | 20 | hiperboliczna | liniowa |
| 3 | 40 | kwadratowa | nasycenie |

Normalną pracę modeluje `Generacja`. Po starcie procesu kocioł pracuje 400 próbek, czyli dwa okresy po 200: 100 próbek grzania (grzałki włączone) i 100 stygnięcia (grzałki wyłączone). Sygnał rośnie od wartości początkowej do ok. 3500, więc przekracza limit 3000 i wraca do zakresu poprawnej pracy.

```c
void Generacja(int i, Stan * danystan, Kociol * danyKociol){
    int t = i%CYKL;
    int start = danyKociol->przesuniecie;
    int u = t - start;
    danystan->nrprobki = i;
    danystan->parametry =0;
    danystan->Temp = 500;
    danystan->Press = 400;
    
    if(u >= 0 && u<400){
        int p = u%200;
        int x = p<100 ? p : 200 - p;   // 0 -> 100 -> 0
        danystan->Temp = Sygnal(danyKociol->typTemp, x, 100, 500, 3500);
        danystan->Press = Sygnal(danyKociol->typPress, x, 100, 400, 3500);
        danystan->parametry |= 1<<POCZ_PROCESU;
        if(p<100){
            danystan->parametry |= 1<<POCZ_GRZALKI;
        }
    }
    GenerujAwarie(i, danystan, danyKociol);
}
```
### 4.4.2 Szum i filtracja
Szum jest addytywny i ma stałą amplitudę ±51 (2,5% środka zakresu pomiarowego). Wynik jest ograniczony do zakresu 0..4094.

```c
void GenerujSzum(unsigned int * wartosc){
    int w = (int)(*wartosc) + rand() % (2*SZUM + 1) - SZUM;
    if(w < 0) w = 0;
    if(w > 4094) w = 4094;
    *wartosc = (unsigned int)w;
}
```

Dane filtrujemy za pomocą średniej z 3 ostatnich pomiarów (aktualnego i dwóch poprzednich). Indeks `i%3` powoduje, że nowy pomiar zastępuje najstarszy. W pierwszej próbce brakuje poprzednich, więc tablica wypełniana jest tą samą wartością.

```c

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
```

### 4.4.3 Generacja sygnałów awarii

Awarie są generowane w osobnej funkcji `GenerujAwarie`, wywoływanej na końcu `Generacja`. Scenariusze zależą od numeru kotła i numeru cyklu (cykle numerowane od 0 do 5), więc w różnych kotłach zdarzają się w różnym czasie i z różną częstotliwością.

| Scenariusz | Kocioł 1 | Kocioł 2 | Kocioł 3 |
|---|---|---|---|
| Obecność w niedozwolonym polu (razy na cykl) | 1 | 2 | 3 |
| Klapa otwarta podczas pracy (w którym cyklu) | każdy | co 2. | co 3. |
| Przegrzanie przy wyłączonym procesie (numer cyklu) | 1 | 2 | 3 |
| Nadciśnienie przy wyłączonym procesie (numer cyklu) | 3 | 4 | 5 |

Zawór bezpieczeństwa otwiera się automatycznie, gdy ciśnienie przekracza limit o ponad 200.
```c
void GenerujAwarie(int i, Stan * danystan, Kociol * k){
    int t = i % CYKL;      // czas w cyklu
    int cykl = i / CYKL;   // numer cyklu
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
```

### 4.4.4 Wykrywanie zdarzeń
`UstawAlarmy` porównuje wartości po filtracji z limitami. Wprowadzono **histerezę**: alarm włącza się powyżej 3000, ale wyłącza dopiero poniżej 2850. Bez niej szum przy granicy włączałby i wyłączał alarm wiele razy w ciągu sekundy.

```c
void UstawAlarmy(Kociol * k){
    unsigned int progT = k->MaxTemp;
    unsigned int progP = k->MaxPress;
    if((k->stanpop.parametry >> POCZ_ALARM_TEMP) & 1) progT -= HISTEREZA;
    if((k->stanpop.parametry >> POCZ_ALARM_PRESS) & 1) progP -= HISTEREZA;
    if(k->Temp > progT) k->danystan.parametry |= 1 << POCZ_ALARM_TEMP;
    if(k->Press > progP) k->danystan.parametry |= 1 << POCZ_ALARM_PRESS;
}
```

`PorownajParametry` porównuje bity stanu aktualnego i poprzedniego operacją XOR (`^`). Zmieniony bit oznacza zdarzenie. Zdarzenie trafia do tablicy struktur i do pliku tekstowego. Licznik zwiększany jest tylko przy wystąpieniu (0 → 1), a powrót do normy jest tylko zapisywany.

```c
void PorownajParametry(FILE * plik, Kociol * k, time_t czas, Zdarzenie * zdarzenia, int * liczba){
    int roznica = k->danystan.parametry ^ k->stanpop.parametry;
    for(int i =0; i<LICZBA_PARAM;i++){
        // i ktory parametr teraz sprawdzamy
        if(!((roznica >>i) & 1)) continue; // jezeli bit sie nie zmienil, przechodzimy do kolejnego
        int poczatek = (k->danystan.parametry>>i) & 1;
        if(poczatek){ // liczymy tylko wystapienia (0 -> 1), nie liczymy powrotow
            k->licznikZmian[i]++;
        }
        // zapis do tablicy struktur
        if(*liczba < MAX_ZDARZEN){
            zdarzenia[*liczba].kociol = k->id;
            zdarzenia[*liczba].typ = i;
            zdarzenia[*liczba].poczatek = poczatek;
            zdarzenia[*liczba].czas = czas;
            (*liczba)++;
        }
        // zapis do pliku tekstowego
        ZapiszZdarzenie(plik,k,i,poczatek,czas);
    }
}

```

`MinMaxTP` aktualizuje najmniejszą i największą wartość oraz sumę do średniej:
```c
void MinMaxTP(Kociol * k){
    if(k->Temp > k->MaxT) k->MaxT = k->Temp;
    if(k->Temp < k->MinT) k->MinT = k->Temp;
    if(k->Press > k->MaxP) k->MaxP = k->Press;
    if(k->Press < k->MinP) k->MinP= k->Press;
    k->SumaT += k->Temp;
    k->SumaP += k->Press;
}
```
### 4.4.5 Plik wynikowy
Plik `zdarzenia.txt` zawiera: nagłówek, datę i godzinę startu, zmiany stanu procesu i grzałek, każde przejście poprawna praca → awaria i awaria → poprawna praca, podsumowanie kotłów, informację o zakończeniu procesu i podsumowanie zbiorcze (liczba zdarzeń ogółem, wg typu i ranking kotłów). Przy sytuacjach nietypowych (proces wyłączony, grzałki wyłączone) do wpisu dodawana jest adnotacja `UWAGA`. Podsumowanie zbiorcze liczone jest z tablicy `zdarzenia`, a sortowanie jest bąbelkowe, malejące.

Dodatkowo program zapisuje `danewygenerowane.txt` z każdą próbką: wartość bez szumu, z szumem i po filtracji oraz flagi proces / grzałki / alarm temperatury / alarm ciśnienia.

Pojedyncze zdarzenie zapisuje funkcja `ZapiszZdarzenie` z pliku `raport.c`. Wpis zawiera czas, numer kotła, nazwę zdarzenia i kierunek zmiany (`WYL -> ZAL` dla procesu i grzałek, `OK -> AWARIA` i `AWARIA -> OK` dla pozostałych), a w sytuacjach nietypowych adnotację `UWAGA`.

```c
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

```

Funkcja `ZapiszKoniec` na końcu symulacji liczy zdarzenia z tablicy `zdarzenia`, zapisuje podsumowanie każdego kotła (uruchomienia, liczba błędów, minimum, średnia i maksimum), czas zakończenia procesu oraz podsumowanie zbiorcze z rankingiem kotłów dla każdego typu zdarzenia.

### 4.4.6 Funkcja `main`

**Kod funkcji main**
```c
int main()
{
     // inicjalizacja ziarna do losowania
     srand((unsigned int)time(NULL));
     Kociol kotly[LICZBA_KOTL];
     Zdarzenie zdarzenia[MAX_ZDARZEN];
     int liczba = 0;
     // kociol, id, przesuniecie startu, rodzaj sygnalu temperatury, rodzaj sygnalu cisnienia
     InicjalizujKociol(&kotly[0], 1,  0, SYG_LINIOWY,       SYG_KWADRATOWY);
     InicjalizujKociol(&kotly[1], 2, 20, SYG_HIPERBOLICZNY, SYG_LINIOWY);
     InicjalizujKociol(&kotly[2], 3, 40, SYG_KWADRATOWY,    SYG_NASYCENIE);

     FILE * plik = fopen("zdarzenia.txt","w");
     FILE * dane = fopen("danewygenerowane.txt","w");
     if(!plik || !dane){
         perror("Problem z plikiem wyjsciowym");
         return 1;
     }

     time_t start = time(NULL);
     ZapiszPoczatek(plik,start);
     fprintf(dane,"Kociol | Temp: bez szumu / z szumem / po filtracji | Press: bez szumu / z szumem / po filtracji | proces grzalki alarmT alarmP\n");
     printf("Kociol | Temp: bez szumu / z szumem / po filtracji | Press: bez szumu / z szumem / po filtracji\n");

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

             if(i >= PROBKA_OD && i < PROBKA_OD + PROBKA_ILE)
                 printf("%d| %u / %u / %u | %u / %u / %u |\n",k-id,bezszumu.Temp,zszumem.Temp,k->Temp,bezszumu.Press,zszumem.Press, k->Press);
             fprintf(dane,"%d| %u / %u / %u | %u / %u / %u | %d %d %d %d\n",k-id,bezszumu.Temp,zszumem.Temp,k->Temp,bezszumu.Press,zszumem.Press, k->Press,
                     (k->danystan.parametry >> POCZ_PROCESU) & 1, (k-danystan.parametry >> POCZ_GRZALKI) & 1,
                     (k->danystan.parametry >> POCZ_ALARM_TEMP) & 1, (k-danystan.parametry >> POCZ_ALARM_PRESS) & 1);
             PorownajParametry(plik, k, start + i, zdarzenia, &liczba);
             MinMaxTP(k);
             k->stanpop = k->danystan;   // zapamietujemy stan na nastepny obieg
         }
     }

     ZapiszKoniec(plik, kotly, start + SAMPLES - 1, zdarzenia, liczba);
     fclose(plik);
     fclose(dane);
     printf("\nZapisano %d zdarzen do pliku zdarzenia.txt\n", liczba);
     return 0;
 } 
```
 
 # 5. Testy

## 5.1 Wydruk z konsoli
Na ekranie wyświetlane jest 15 próbek (od `PROBKA_OD` = 0). W każdej linii są kolejno: numer kotła, temperatura (bez szumu / z szumem / po filtracji) i ciśnienie (bez szumu / z szumem / po filtracji).
  
```text
Kociol | Temp: bez szumu / z szumem / po filtracji | Press: bez szumu / z szumem / po filtracji
Probka: 0
1| 500 / 483 / 483 | 400 / 428 / 428 |
2| 500 / 534 / 534 | 400 / 351 / 351 |
3| 500 / 477 / 477 | 400 / 439 / 439 |
Probka: 1
1| 530 / 581 / 515 | 400 / 406 / 420 |
2| 500 / 523 / 530 | 400 / 398 / 366 |
3| 500 / 537 / 497 | 400 / 368 / 415 |
Probka: 2
1| 560 / 576 / 546 | 401 / 363 / 399 |
2| 500 / 544 / 533 | 400 / 382 / 377 |
3| 500 / 517 / 510 | 400 / 403 / 403 |
Probka: 3
1| 589 / 637 / 598 | 402 / 355 / 374 |
2| 500 / 540 / 535 | 400 / 405 / 395 |
3| 500 / 496 / 516 | 400 / 380 / 383 |
Probka: 4
1| 620 / 608 / 607 | 404 / 399 / 372 |
2| 500 / 471 / 518 | 400 / 418 / 401 |
3| 500 / 527 / 513 | 400 / 376 / 386 |
Probka: 5
1| 650 / 617 / 620 | 407 / 456 / 403 |
2| 500 / 521 / 510 | 400 / 372 / 398 |
3| 500 / 530 / 517 | 400 / 357 / 371 |
Probka: 6
1| 679 / 712 / 645 | 411 / 439 / 431 |
2| 500 / 463 / 485 | 400 / 404 / 398 |
3| 500 / 487 / 514 | 400 / 424 / 385 |
Probka: 7
1| 710 / 717 / 682 | 415 / 385 / 426 |
2| 500 / 537 / 507 | 400 / 448 / 408 |
3| 500 / 452 / 489 | 400 / 444 / 408 |
Probka: 8
1| 740 / 727 / 718 | 419 / 390 / 404 |
2| 500 / 489 / 496 | 400 / 450 / 434 |
3| 500 / 542 / 493 | 400 / 448 / 438 |
Probka: 9
1| 769 / 732 / 725 | 425 / 388 / 387 |
2| 500 / 495 / 507 | 400 / 442 / 446 |
3| 500 / 532 / 508 | 400 / 350 / 414 |
Probka: 10
1| 800 / 779 / 746 | 431 / 394 / 390 |
2| 500 / 459 / 481 | 400 / 370 / 420 |
3| 500 / 551 / 541 | 400 / 434 / 410 |
Probka: 11
1| 830 / 840 / 783 | 437 / 475 / 419 |
2| 500 / 526 / 493 | 400 / 412 / 408 |
3| 500 / 539 / 540 | 400 / 402 / 395 |
Probka: 12
1| 859 / 900 / 839 | 444 / 430 / 433 |
2| 500 / 549 / 511 | 400 / 398 / 393 |
3| 500 / 479 / 523 | 400 / 377 / 404 |
Probka: 13
1| 890 / 902 / 880 | 452 / 451 / 452 |
2| 500 / 529 / 534 | 400 / 436 / 415 |
3| 500 / 551 / 523 | 400 / 408 / 395 |
Probka: 14
1| 920 / 942 / 914 | 460 / 451 / 444 |
2| 500 / 461 / 513 | 400 / 409 / 414 |
3| 500 / 514 / 514 | 400 / 439 / 408 |

 Zapisano 436 zdarzen do pliku zdarzenia.txt

```

## 5.2 Plik zdarzeń: start i praca normalna
Początek pliku (nagłówek, start układu i uruchomienia kotłów w różnych chwilach):

```text
Monitorowanie procesu wytwarzania pary technologicznej
Dane zbierane dla 3 kotlow
Start: 2026-12-19 12:17:37
2026-12-19 12:17:37 | Kociol 1 | Proces: WYL -> ZAL
2026-12-19 12:17:37 | Kociol 1 | Grzalki: WYL -> ZAL
2026-12-19 12:17:57 | Kociol 2 | Proces: WYL -> ZAL
2026-12-19 12:17:57 | Kociol 2 | Grzalki: WYL -> ZAL
2026-12-19 12:18:17 | Kociol 3 | Proces: WYL -> ZAL
2026-12-19 12:18:17 | Kociol 3 | Grzalki: WYL -> ZAL
```

## 5.3 Awaria i powrót do pracy poprawnej (kocioł 1)
Moment przekroczenia limitu temperatury (flaga `alarmT` zmienia się z 0 na 1, próbki 85 i 86):
```text
Kociol | Temp: bez szumu / z szumem / po filtracji | Press: bez szumu / z szumem / po filtracji | proces grzalki alarmT alarmP
Probka: 85 | Czas: 2026-12-19 12:19:02
1| 3050 / 3018 / 2996 | 2639 / 2607 / 2596 | 1 1 0 0
2| 3043 / 3042 / 3014 | 2415 / 2367 / 2357 | 1 1 1 0
3| 1107 / 1073 / 1081 | 2562 / 2524 / 2506 | 1 1 0 0
Probka: 86 | Czas: 2026-12-19 12:19:03
1| 3080 / 3038 / 3022 | 2692 / 2709 / 2649 | 1 1 1 0
2| 3060 / 3056 / 3047 | 2446 / 2489 / 2408 | 1 1 1 0
3| 1134 / 1185 / 1120 | 2596 / 2610 / 2545 | 1 1 0 0
```

Powrót do poprawnej pracy po spadku poniżej 2850 (próbki 122 i 123):

```text
Kociol | Temp: bez szumu / z szumem / po filtracji | Press: bez szumu / z szumem / po filtracji | proces grzalki alarmT alarmP
Probka: 122 | Czas: 2026-12-19 12:19:39
1| 2840 / 2802 / 2869 | 2286 / 2334 / 2322 | 1 0 1 0
2| 3479 / 3515 / 3487 | 3438 / 3391 / 3436 | 1 0 1 1
3| 2517 / 2507 / 2475 | 3399 / 3375 / 3378 | 1 1 0 1
Probka: 123 | Czas: 2026-12-19 12:19:40
1| 2810 / 2762 / 2814 | 2237 / 2261 / 2293 | 1 0 0 0
2| 3469 / 3479 / 3484 | 3407 / 3373 / 3400 | 1 0 1 1
3| 2566 / 2591 / 2516 | 3410 / 3374 / 3370 | 1 1 0 1
```
## 5.4 Sytuacje nietypowe
**Proces niewłączony.** Kocioł wyłączony utrzymuje wartości spoczynkowe (około 500 i 400), wszystkie flagi są równe 0:
```text
Kociol | Temp: bez szumu / z szumem / po filtracji | Press: bez szumu / z szumem / po filtracji | proces grzalki alarmT alarmP
Probka: 455 | Czas: 2026-12-19 12:25:12
1| 500 / 511 / 484 | 400 / 408 / 415 | 0 0 0 0
2| 500 / 535 / 519 | 400 / 440 / 390 | 0 0 0 0
3| 500 / 535 / 516 | 400 / 392 / 407 | 0 0 0 0
```
**Przegrzanie przy wyłączonym procesie (temperatura).** Wartość sygnału wynosi 3300 przy `proces = 0`. Filtr potrzebuje kilku próbek, żeby przekroczyć próg, więc `alarmT` zapala się z krótkim opóźnieniem (próbki 1100 i 1115):
```text
Kociol | Temp: bez szumu / z szumem / po filtracji | Press: bez szumu / z szumem / po filtracji | proces grzalki alarmT alarmP

Probka: 1100 | Czas: 2026-12-19 12:35:57
1| 3300 / 3298 / 1445 | 400 / 407 / 408 | 0 0 0 0
2| 500 / 497 / 502 | 400 / 352 / 389 | 0 0 0 0
3| 500 / 484 / 498 | 400 / 447 / 438 | 0 0 0 0
Probka: 1115 | Czas: 2026-12-19 12:36:12
1| 3300 / 3347 / 3319 | 400 / 439 / 411 | 0 0 1 0
2| 500 / 484 / 498 | 400 / 382 / 396 | 0 0 0 0
3| 500 / 532 / 519 | 400 / 374 / 399 | 0 0 0 0
```
**Nadciśnienie przy wyłączonym procesie.** Analogiczna sytuacja dla ciśnienia (próbki 2340 i 2352):
```text
Kociol | Temp: bez szumu / z szumem / po filtracji | Press: bez szumu / z szumem / po filtracji | proces grzalki alarmT alarmP

Probka: 2340 | Czas: 2026-12-19 12:56:37
1| 500 / 487 / 468 | 3300 / 3278 / 1356 | 0 0 0 0
2| 500 / 522 / 536 | 400 / 362 / 384 | 0 0 0 0
3| 500 / 482 / 486 | 400 / 389 / 411 | 0 0 0 0
Probka: 2352 | Czas: 2026-12-19 12:56:49
1| 500 / 486 / 495 | 3300 / 3335 / 3302 | 0 0 0 1
2| 500 / 521 / 505 | 400 / 426 / 415 | 0 0 0 0
3| 500 / 458 / 505 | 400 / 363 / 397 | 0 0 0 0
```
**Wpisy w pliku zdarzeń z adnotacją o wyłączonym procesie** (po jednym dla każdego kotła, osobno temperatura i ciśnienie):
```text
2026-12-19 12:35:59 | Kociol 1 | Przekroczona temperatura: OK -> AWARIA (UWAGA: proces wylaczony)
2026-12-19 12:45:59 | Kociol 2 | Przekroczona temperatura: OK -> AWARIA (UWAGA: proces wylaczony)
2026-12-19 12:55:59 | Kociol 3 | Przekroczona temperatura: OK -> AWARIA (UWAGA: proces wylaczony)
2026-12-19 12:56:39 | Kociol 1 | Przekroczone cisnienie: OK -> AWARIA (UWAGA: proces wylaczony)
2026-12-19 13:06:39 | Kociol 2 | Przekroczone cisnienie: OK -> AWARIA (UWAGA: proces wylaczony)
2026-12-19 13:16:39 | Kociol 3 | Przekroczone cisnienie: OK -> AWARIA (UWAGA: proces wylaczony)
```
**Grzałki wyłączone, a limit nadal przekroczony.** Po osiągnięciu szczytu grzałki się wyłączają, a temperatura i ciśnienie pozostają ponad limitem, dopóki kocioł nie ostygnie:
```text

2026-12-19 12:19:17 | Kociol 1 | Grzalki: ZAL -> WYL (UWAGA: grzalki wylaczone przy przekroczonym limicie)

2026-12-19 12:19:37 | Kociol 2 | Grzalki: ZAL -> WYL (UWAGA: grzalki wylaczone przy przekroczonym limicie)

2026-12-19 12:19:57 | Kociol 3 | Grzalki: ZAL -> WYL (UWAGA: grzalki wylaczone przy przekroczonym limicie)

```
## 5.5 Podsumowanie z pliku
Program zapisał łącznie 436 zdarzeń (zmiany stanu procesu, grzałek i wszystkie awarie, razem z powrotami).
```text

=== PODSUMOWANIE KOTLOW ===

Kociol 1 | uruchomien: 6 | zalaczen grzalek: 12 | bledow: 51
  Temp  min: 455 | srednia: 1515 | max: 3500
  Press min: 354 | srednia: 1104 | max: 3480
Kociol 2 | uruchomien: 6 | zalaczen grzalek: 12 | bledow: 54
  Temp  min: 453 | srednia: 1866 | max: 3526
  Press min: 355 | srednia: 1448 | max: 3495
Kociol 3 | uruchomien: 6 | zalaczen grzalek: 12 | bledow: 59
  Temp  min: 454 | srednia: 1182 | max: 3482
  Press min: 352 | srednia: 1792 | max: 3541
Zakonczenie procesu: 2026-12-19 13:17:36
=== PODSUMOWANIE ZBIORCZE ===
Wszystkich zdarzen awaryjnych: 164
Kotly wg liczby wszystkich zdarzen (malejaco): K3=59 K2=54 K1=51
Zdarzenia wg typu:
Obecnosc w strefie (razem 36): K3=18 K2=12 K1=6
Zawor bezpieczenstwa (razem 39): K1=13 K2=13 K3=13
Klapa kotla (razem 11): K1=6 K2=3 K3=2
Przekroczona temperatura (razem 39): K1=13 K2=13 K3=13
Przekroczone cisnienie (razem 39): K1=13 K2=13 K3=13
```

# 6. Wnioski
- Program realizuje łańcuch kroków z zadania: sygnał czysty → szum → filtracja → analiza → archiwizacja. Zdarzenia zapisywane są do pliku i do tablicy struktur, na podstawie której liczone są podsumowania.
- Filtracja średnią z 3 próbek ogranicza liczbę sytuacji przekroczenia limitów wynikających z losowości i symulowanej niedokładności pomiaru, ale wprowadza opóźnienie sygnału.
- Histereza (150 jednostek) jest wymagana: dzięki niej każde przekroczenie limitu daje dokładnie jedno zdarzenie „awaria” i jedno „powrót”, a bez histerezy szum generowałby wiele fałszywych zdarzeń kiedy temperura była by na granicy.
- Zróżnicowanie danych testowych (różne funkcje sygnału, opóźnienia startu i scenariusze awarii) sprawia, że kotły generują różną liczbę zdarzeń, a alarmy nie pojawiają się w tych samych chwilach. Najwięcej zdarzeń ma kocioł 3, który najczęściej wchodzi w strefę zabronioną.
- Sytuacje nietypowe (proces wyłączony, grzałki wyłączone przy przekroczonym limicie) są poprawnie wykrywane i oznaczane w pliku adnotacją `UWAGA`.
- Elementy do dalszego rozwoju: czas jest symulowany (1 próbka = 1 s), limity i awarie są stale ustawione, a algorytm generacji jest uproszczonym modelem, a nie odwzorowaniem rzeczywistego procesu. Rozwinięciem mogłoby być wczytywanie limitów z pliku, losowa generacja awarii oraz dokładniejszy i bardziej spójny model generacji danych, zbliżony do rzeczywistego.