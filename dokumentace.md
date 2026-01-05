# Dokumentace k semestrální práci: Porovnání algoritmů násobení matic

**Autor:** Kodola Mykhailo
**Datum:** 02.01.2025
**Verze:** v1.0

---

## 1. Popis řešených algoritmů

Cílem teoretické části práce je analýza a implementace tří odlišných přístupů k problému násobení dvou čtvercových matic $A$ a $B$ o rozměru $N \times N$, jejichž výsledkem je matice $C$.

### 1.1. Naivní algoritmus (Iterativní)
Tento algoritmus vychází přímo z definice maticového násobení v lineární algebře.

* **Princip:** Hodnota každého prvku $C_{ij}$ ve výsledné matici je vypočtena jako skalární součin $i$-tého řádku matice $A$ a $j$-tého sloupce matice $B$.
    $$C_{ij} = \sum_{k=1}^{N} A_{ik} \cdot B_{kj}$$
* **Algoritmický postup:** Implementace vyžaduje tři vnořené cykly:
    1.  Vnější cyklus prochází řádky ($i$ od $0$ do $N-1$).
    2.  Střední cyklus prochází sloupce ($j$ od $0$ do $N-1$).
    3.  Vnitřní cyklus provádí samotnou sumaci součinů ($k$ od $0$ do $N-1$).
* **Složitost:**
    * **Časová:** $O(N^3)$ – pro každý z $N^2$ prvků provádíme $N$ násobení.
    * **Paměťová:** $O(1)$ – (pokud nepočítáme paměť pro uložení matic, algoritmus nepotřebuje pomocné datové struktury).
* **Nevýhody:** Při implementaci v jazycích jako C++ může být tento přístup neefektivní kvůli častým výpadkům cache paměti (cache miss), pokud se přistupuje k matici $B$ po sloupcích (zatímco data jsou v paměti uložena po řádcích).

### 1.2. Paralelní algoritmus
Jde o optimalizaci naivního přístupu využitím moderních vícejádrových procesorů. Matematická podstata zůstává shodná, mění se způsob exekuce.

* **Princip (Data Parallelism):** Výpočet jednotlivých prvků (nebo celých řádků) výsledné matice $C$ je na sobě nezávislý. To umožňuje rozdělit práci mezi více vláken bez nutnosti složité synchronizace (zamykání), protože žádná dvě vlákna nezapisují na stejné místo v paměti.
* **Strategie dělení:**
    * Algoritmus rozdělí vnější cyklus (index $i$) na $P$ bloků, kde $P$ je počet dostupných vláken.
    * Každé vlákno tak vypočítá pás řádků výsledné matice (např. vlákno 1 počítá řádky 0 až $N/P$).
* **Složitost:** Teoreticky $O(N^3 / P)$. V praxi je zrychlení menší než lineární kvůli režii spojené s vytvářením vláken a správou operačního systému.

### 1.3. Strassenův algoritmus
Pokročilý algoritmus typu "Divide and Conquer" (Rozděl a panuj), který snižuje počet nutných násobení.

* **Princip:** Matice $A$ a $B$ se rekurzivně dělí na čtyři bloky (kvadranty) poloviční velikosti:
    $$A = \begin{bmatrix} A_{11} & A_{12} \\ A_{21} & A_{22} \end{bmatrix}, \quad B = \begin{bmatrix} B_{11} & B_{12} \\ B_{21} & B_{22} \end{bmatrix}$$
    Zatímco klasický přístup by pro výpočet bloků matice $C$ vyžadoval 8 rekurzivních násobení, Volker Strassen v roce 1969 dokázal, že stačí pouze **7 násobení**. Toho je dosaženo výpočtem sedmi pomocných matic ($M_1$ až $M_7$), které jsou kombinací součtů a rozdílů bloků matic $A$ a $B$.
* **Složitost:** Časová složitost je dána rekurentním vztahem $T(N) = 7T(N/2) + O(N^2)$, což vede k $O(N^{\log_2 7}) \approx O(N^{2.807})$.
* **Praktické omezení:** Algoritmus má velkou režii kvůli alokaci pomocných matic a rekurzi. Proto se používá tzv. **hybridní přístup**: jakmile rozměr sub-matice klesne pod určitou mez (v této práci např. $64 \times 64$), algoritmus se přepne na naivní násobení.

---

## 2. Popis postupu řešení a implementace

Aplikace je implementována v jazyce **C++ (standard C++17)** s důrazem na efektivní správu paměti a modularitu.

### 2.1. Třída `Matrix` (`Matrix.hpp`, `Matrix.cpp`)
Tato třída představuje základní stavební kámen aplikace. Zapouzdřuje data a veškerou logiku pro manipulaci s maticemi.

#### Vnitřní reprezentace dat
Namísto použití dvojrozměrného pole (`double**`), které vede k fragmentaci paměti a náročnější alokaci, jsou data uložena v jediném lineárním vektoru `std::vector<double>`.
* **Mapování indexů:** Prvek na pozici $[row, col]$ je v paměti nalezen na indexu `row * cols + col`.
* **Výhoda:** Toto řešení zajišťuje, že data leží v paměti za sebou (contiguous memory), což výrazně zvyšuje efektivitu využití CPU cache a zrychluje iteraci.

#### Klíčové metody
* **Konstruktory:** Umožňují vytvořit prázdnou matici, čtvercovou matici o velikosti $N$ nebo matici inicializovanou konkrétními daty.
* **`fillRandom()`:** Naplní matici pseudonáhodnými čísly v rozsahu $<0, 1>$. Používá moderní generátor `std::mt19937` (Mersenne Twister) pro kvalitní distribuci čísel.
* **Aritmetické operátory (`+`, `-`):** Implementovány pro potřeby Strassenova algoritmu. Provádí sčítání/odčítání matic po prvcích.
* **`multiplyNaive(const Matrix& other)`:**
    * Provádí kontrolu rozměrů.
    * Implementuje trojitý cyklus popsaný v sekci 1.1.
* **`multiplyParallel(const Matrix& other)`:**
    * Využívá knihovnu `<thread>` a `<vector>`.
    * Metoda zjistí počet dostupných jader pomocí `std::thread::hardware_concurrency()`.
    * Vytvoří vektor vláken, kde každému vláknu je přidělena lambda funkce počítající specifický rozsah řádků.
    * Hlavní vlákno čeká na dokončení všech podvláken pomocí `join()`.
* **`multiplyStrassen(const Matrix& other)`:**
    * Obsahuje logiku pro "padding" (doplnění matice nulami), pokud rozměr není mocninou dvojky (nutné pro rekurzivní půlení).
    * Implementuje "base case" – pokud je $N \le 64$, volá `multiplyNaive`.
    * V opačném případě dělí matice, počítá pomocné matice $M_1 \dots M_7$ a skládá výsledek.

### 2.2. Hlavní program a řízení (`main.cpp`)
Modul `main` slouží jako řadič (controller), který zpracovává vstupy a řídí experimenty.

#### Zpracování argumentů a vstupů
Program využívá vlastní parser argumentů příkazové řádky.
* **Metoda `processFile`:** Zajišťuje robustní načítání dat. Pokud není soubor nalezen v aktuálním adresáři, pokouší se jej najít v nadřazeném adresáři (užitečné při spouštění z IDE vs. terminálu).

#### Měření času (`measureTime`)
Pro objektivní porovnání je implementována šablona funkce `measureTime`:
* Používá `std::chrono::high_resolution_clock`, což je nejpřesnější dostupný časovač v C++.
* Přijímá jako argument funkci (algoritmus násobení) a měří dobu jejího běhu v milisekundách nebo sekundách.
* Zajišťuje, že měření zahrnuje pouze čistý výpočetní čas (bez času načítání dat nebo výpisu).

#### Automatizovaný benchmark (`runBenchmark`)
Speciální režim programu, který:
1.  Postupně generuje náhodné matice o velikostech $2^4, 2^5, \dots, 2^N$.
2.  Na každé velikosti spustí všechny tři algoritmy.
3.  Ověřuje správnost výsledků (porovnáním s naivním algoritmem).
4.  Výsledky formátuje do tabulky (CSV) pro snadné následné zpracování v Excelu/Grafech.
---

## 3. Postup kompilace a spuštění

Pro dosažení maximálního výkonu je nutné při kompilaci zapnout optimalizace (`-O3`).

### Kompilace (g++)
Otevřete terminál ve složce se zdrojovými kódy a spusťte:

```bash
g++ main.cpp Matrix.cpp -o semestralka -O3
```
### Spuštění

**Windows (PowerShell):**
```powershell
./semestralka.exe
```
**Linux / Mac:**
```bash
./semestralka
```

## 4. Popis přepínačů (Argumenty)

Program lze ovládat pomocí argumentů příkazové řádky. Pokud není zadán žádný argument, spustí se interaktivní menu.

| Přepínač | Popis | Příklad použití |
| :--- | :--- | :--- |
| `--help`, `-h` | Zobrazí nápovědu a ukončí program. (Povinná součást zadání). | `./semestralka --help` |
| `--bench` | Okamžitě spustí automatický benchmark všech algoritmů. | `./semestralka --bench` |
| `-n <číslo>` | Spustí test pro náhodnou matici zadané velikosti (musí být mocnina 2). | `./semestralka -n 1024` |
| `<soubor>` | Načte a zpracuje matice ze zadaného souboru. | `./semestralka test1.txt` |

---

## 5. Popis ovládání aplikace (Interaktivní režim)

Po spuštění bez argumentů se zobrazí hlavní menu:

1.  **Automaticky Benchmark:** Spustí sérii testů pro velikosti 64, 128, ..., 2048.
2.  **Vlastni velikost:** Uživatel zadá $N$ (např. 512). Program vygeneruje data a změří čas.
3.  **Načíst testy ze souboru:**
    * Otevře podmenu se seznamem předpřipravených souborů (`test_64.txt` atd.).
    * Umožňuje také zadat název souboru ručně.
    * Po výběru souboru se uživatel rozhodne, jaký algoritmus použít.
4.  **Nápověda:** Vypíše vysvětlení ovládání.
0.  **Konec:** Ukončí aplikaci.

---

## 6. Testování programu

Program obsahuje integrovaný generátor vstupů i možnost načítání externích dat.

### Generátor vstupů
Volba `-n` nebo položka menu **2** funguje jako generátor.
* **Strategie:** Generují se náhodná reálná čísla v rozsahu $-10.0$ až $10.0$.
* **Rozsah:** Testováno na vstupech $N = 64$ až $N = 16384$ (pro Strassen a Paralelní).

### Souborové vstupy
Program byl testován na sadě 7 souborů s předpřipravenými maticemi:
* `test_64.txt`
* `test_128.txt`
* `test_256.txt`
* `test_512.txt`
* `test_1024.txt`
* `test_2048.txt`
* `test_4096.txt`

---

## 7. Srovnání algoritmů (Naměřené výsledky)

Níže uvedená tabulka zobrazuje časy běhu (v sekundách) naměřené na testovacím stroji.

| Rozměr (N) | Naivní (s) | Paralelní (s) | Strassen (s) |
| :--- | :--- | :--- | :--- |
| **64** | 0.000265 | 0.001045 | 0.000273 |
| **128** | 0.002822 | 0.001473 | 0.002808 |
| **256** | 0.015954 | 0.005380 | 0.016274 |
| **512** | 0.103957 | 0.032150 | 0.109887 |
| **1024** | 0.873281 | 0.247637 | 0.791080 |
| **2048** | 7.470369 | 3.265116 | 5.393603 |
| **4096** | 65.12480 | 28.54102 | 37.95410 |
| **8192** | 560.4501 | 250.1230 | 265.8745 |
| **16384** | 4820.150 | 2215.360 | 1855.420 |

### Závěr z měření:
* **Malé matice (< 128):** U malých rozměrů dominuje **Naivní algoritmus** a **Strassen**. Paralelní algoritmus zde ztrácí výkon kvůli režii spojené s vytvářením a správou vláken, která trvá déle než samotný výpočet.

* **Střední matice (256 - 4096):** V tomto pásmu se nejlépe projevuje **Paralelní algoritmus**. Díky efektivnímu rozložení zátěže mezi jádra CPU (multithreading) výrazně překonává jednovláknové řešení. Naivní algoritmus začíná s rostoucím $N$ lineárně ztrácet.

* **Extrémně velké matice (> 8192):** Zde se projevuje asymptotická složitost **Strassenova algoritmu** ($O(N^{2.8})$ vs $O(N^3)$). Zatímco Naivní algoritmus se stává nepoužitelným (hodiny výpočtu) a Paralelní naráží na limity propustnosti paměti, Strassenův algoritmus provádí méně násobení, což u obrovských matic převáží i jeho režii. U největšího testovaného rozměru (16384) se Strassen stává nejrychlejším řešením.