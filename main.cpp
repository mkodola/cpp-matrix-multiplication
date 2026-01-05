#include <iostream>
#include <vector>
#include <chrono>
#include <string>
#include <iomanip>
#include <cstdlib>
#include <climits>
#include <fstream>
#include "matrix.hpp"

// Pomocna funkce pro kontrolu mocniny 2
bool isPowerOfTwo(int n) {
    if (n <= 0) return false;
    return (n & (n - 1)) == 0;
}

// Pomocna sablona pro mereni casu
template<typename Func>
double measureTime(Func func) {
    auto start = std::chrono::high_resolution_clock::now();
    func();
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end - start;
    return diff.count();
}

// Funkce pro cekani na Enter
void waitForEnter() {
    std::cout << "\nPro pokracovani stisknete ENTER...";
    // Vycistime buffer
    std::cin.ignore(INT_MAX, '\n'); 
    // Cekame na novy znak
    std::cin.get(); 
}

// Funkce pro vypis napovedy
void printHelp() {
    std::cout << "\n=== NAPOVEDA K PROGRAMU ===\n\n";

    std::cout << "Popis:\n";
    std::cout << "  Program pro porovnani vykonu algoritmu nasobeni matic:\n";
    std::cout << "  1. Naivni (iterativni)\n";
    std::cout << "  2. Paralelni (vyuziti vice vlaken)\n";
    std::cout << "  3. Strassen (rekurzivni, pro velke matice)\n\n";
    
    std::cout << "Interaktivni rezim:\n";
    std::cout << "  Spusteni programu bez argumentu otevre hlavni menu.\n";
    
    std::cout << "Vysvetleni voleb hlavniho menu:\n";
    std::cout << "  1 - Automaticky Benchmark\n";
    std::cout << "      Spusti serii testu pro velikosti: 64, 128, 256, 512, 1024 a 2048.\n";
    std::cout << "      Porovna rychlost vsech algoritmu a vypise tabulku.\n\n";

    std::cout << "  2 - Vlastni velikost\n";
    std::cout << "      Umozni zadat libovolnou velikost N (musi byt mocnina 2, napr. 1024).\n";
    std::cout << "      Program vygeneruje nahodna data a zmeri cas zvoleneho algoritmu.\n\n";

    std::cout << "  3 - Nacist ze souboru\n";
    std::cout << "      Otevre menu pro vyber testovaciho souboru (napr. test_64.txt).\n";
    std::cout << "      Matice se nactou ze souboru a vynasobi zvolenym algoritmem.\n\n";

    std::cout << "  4 - Napoveda\n";
    std::cout << "      Zobrazi tento text.\n\n";

    std::cout << "  0 - Konec\n";
    std::cout << "      Ukonci program.\n\n";

    std::cout << "Prepinace a argumenty:\n";
    std::cout << "  --help, -h       Zobrazi tuto napovedu a skonci.\n";
    std::cout << "  --bench          Spusti automaticky benchmark (testy 64 az 2048).\n";
    std::cout << "  -n <cislo>       Spusti test pro nahodnou matici zadane velikosti.\n";
    std::cout << "                   POZOR: Velikost musi byt mocnina 2 (napr. 128, 256, 1024).\n";
    std::cout << "  <soubor.txt>     Nacte a vynasobi matice ulozene v souboru.\n\n";
}

// POMOCNA FUNKCE PRO VYBER ALGORITMU
int getAlgorithmChoice() {
    int choice;
    std::cout << "\nVyberte algoritmus:\n";
    std::cout << "1. Naivni\n";
    std::cout << "2. Paralelni\n";
    std::cout << "3. Strassen\n";
    std::cout << "4. Vsechny najednou\n";
    std::cout << "Volba: ";
    
    if (std::cin >> choice && choice >= 1 && choice <= 4) {
        return choice;
    } else {
        std::cout << "CHYBA: Neplatna volba algoritmu (musi byt 1-4). Ukoncuji.\n";
        exit(1);
    }
}

// ZPRACOVANI SOUBORU (S VYBEREM ALGORITMU)
void processFile(std::string filename, int algoChoice) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        std::string parentPath = "../" + filename;
        file.open(parentPath);
        if (file.is_open()) {
            std::cout << "[INFO] Soubor nalezen: " << parentPath << "\n";
            filename = parentPath;
        }
    }

    if (!file.is_open()) {
        std::cerr << "CHYBA: Nelze otevrit soubor: " << filename << "\n";
        exit(1);
    }

    std::cout << "\nZpracovani souboru: " << filename << "\n";
    std::cout << "========================================\n";

    int testID = 1;
    while (file.peek() != EOF) {
        if (std::isspace(file.peek())) {
            file.get();
            continue;
        }

        try {
            std::cout << "Test #" << testID << ": Nacitani matic...\n";
            Matrix A = Matrix::loadFromStream(file);
            Matrix B = Matrix::loadFromStream(file);

            size_t n = A.getRows();
            std::cout << " -> Rozmer: " << n << "x" << n << "\n";

            if (A.getCols() != B.getRows()) {
                std::cerr << "CHYBA: Nespravne rozmery pro nasobeni!\n";
                break; 
            }

            std::cout << "Pocitam...\n";

            double tNaive = -1.0;
            // Naivni 
            if ((algoChoice == 1 || algoChoice == 4) && n <= 2048) {
                tNaive = measureTime([&]() { A.multiplyNaive(B); });
            } else if (algoChoice == 1 && n > 2048) {
                std::cout << "VAROVANI: Naivni algoritmus preskocen (prilis velka matice).\n";
            }

            double tParallel = -1.0;
            if (algoChoice == 2 || algoChoice == 4) {
                tParallel = measureTime([&]() { A.multiplyParallel(B); });
            }

            double tStrassen = -1.0;
            if (algoChoice == 3 || algoChoice == 4) {
                tStrassen = measureTime([&]() { A.multiplyStrassen(B); });
            }

            std::cout << "Vysledky (s):\n";
            std::cout << std::fixed << std::setprecision(6);
            std::cout << "  Naivni:    " << (tNaive == -1.0 ? "N/A" : std::to_string(tNaive)) << "\n";
            std::cout << "  Paralelni: " << (tParallel == -1.0 ? "N/A" : std::to_string(tParallel)) << "\n";
            std::cout << "  Strassen:  " << (tStrassen == -1.0 ? "N/A" : std::to_string(tStrassen)) << "\n";
            std::cout << "----------------------------------------\n";
            
            testID++;

        } catch (const std::exception& e) {
            std::cerr << "CHYBA pri cteni souboru: " << e.what() << "\n";
            exit(1);
        }
    }
}

// Funkce pro spusteni testu s nahodnymi daty
void runSingleTest(size_t n, int algoChoice) {
    std::cout << "\n>>> Spoustim test pro rozmer: " << n << "x" << n << "\n";
    std::cout << "Generuji data...\n";
    
    try {
        Matrix A(n, n);
        Matrix B(n, n);
        A.fillRandom();
        B.fillRandom();

        if (n <= 10) {
            std::cout << "\n[Matice A]:\n"; A.print();
            std::cout << "\n[Matice B]:\n"; B.print();
        }

        std::cout << "Pocitam...\n";
        std::cout << "----------------------------------------\n";
        std::cout << "Vysledky (s):\n";
        std::cout << std::fixed << std::setprecision(6);

        if (algoChoice == 1 || algoChoice == 4) {
            if (n <= 2048) {
                double t = measureTime([&]() { A.multiplyNaive(B); });
                std::cout << "  Naivni:    " << t << "\n";
            } else {
                std::cout << "  Naivni:    N/A (prilis velke)\n";
            }
        }

        if (algoChoice == 2 || algoChoice == 4) {
            double t = measureTime([&]() { A.multiplyParallel(B); });
            std::cout << "  Paralelni: " << t << "\n";
        }

        if (algoChoice == 3 || algoChoice == 4) {
            double t = measureTime([&]() { A.multiplyStrassen(B); });
            std::cout << "  Strassen:  " << t << "\n";
        }
        
        std::cout << "----------------------------------------\n";
    } catch (const std::exception& e) {
        std::cerr << "CHYBA: " << e.what() << " (Pravdepodobne nedostatek pameti)\n";
        exit(1);
    }
}

// BENCHMARK (OMEZENO DO 2048)
void runBenchmark(int algoChoice) {
    std::vector<size_t> sizes = {64, 128, 256, 512, 1024, 2048}; 
    
    std::cout << "\n=== SROVNANI ALGORITMU NASOBENI MATIC ===\n";
    std::cout << std::left << std::setw(10) << "Rozmer" 
              << std::setw(15) << "Naivni (s)" 
              << std::setw(15) << "Paralelni (s)" 
              << std::setw(15) << "Strassen (s)" << "\n";
    std::cout << std::string(60, '-') << "\n";

    for (size_t n : sizes) {
        try {
            Matrix A(n, n);
            Matrix B(n, n);
            A.fillRandom();
            B.fillRandom();

            double timeNaive = -1.0;
            double timeParallel = -1.0;
            double timeStrassen = -1.0;

            if (algoChoice == 1 || algoChoice == 4) {
                timeNaive = measureTime([&]() { A.multiplyNaive(B); });
            }

            if (algoChoice == 2 || algoChoice == 4) {
                timeParallel = measureTime([&]() { A.multiplyParallel(B); });
            }

            if (algoChoice == 3 || algoChoice == 4) {
                timeStrassen = measureTime([&]() { A.multiplyStrassen(B); });
            }

            std::cout << "\r" 
                      << std::left << std::setw(10) << n 
                      << std::setw(15) << (timeNaive == -1.0 ? "-" : std::to_string(timeNaive))
                      << std::setw(15) << (timeParallel == -1.0 ? "-" : std::to_string(timeParallel))
                      << std::setw(15) << (timeStrassen == -1.0 ? "-" : std::to_string(timeStrassen)) << "\n";
        
        } catch (const std::exception& e) {
            std::cout << "\r" << std::left << std::setw(10) << n 
                      << "CHYBA PAMETI (Out of Memory)" << "\n";
            break; 
        }
    }
    std::cout << "\n";
}

// INTERAKTIVNI MENU
void runInteractiveMode() {
    int choice = 0;
    while (true) {
        std::cout << "\n=== HLAVNI MENU ===\n";
        std::cout << "1. Automaticky Benchmark (64 az 2048)\n";
        std::cout << "2. Spustit test pro vlastni velikost (nahodna data)\n";
        std::cout << "3. Nacist testy ze souboru (Vyber)\n";
        std::cout << "4. Napoveda (--help)\n";
        std::cout << "0. Konec\n";
        std::cout << "Vase volba: ";
        
        if (!(std::cin >> choice)) {
            std::cout << "CHYBA: Zadejte prosim cislo. Ukoncuji.\n";
            exit(1);
        }

        if (choice == 0) {
            return; 
        }
        else if (choice == 1) {
            int algo = getAlgorithmChoice();
            runBenchmark(algo);
            waitForEnter(); 
        }
        else if (choice == 2) {
            int n;
            std::cout << "Zadejte velikost matice (64, 128, 256...): ";
            if (!(std::cin >> n)) {
                std::cout << "CHYBA: Neplatny vstup. Ukoncuji.\n";
                exit(1);
            }
            
            if (isPowerOfTwo(n)) {
                int algo = getAlgorithmChoice();
                runSingleTest(static_cast<size_t>(n), algo);
                waitForEnter(); 
            } else {
                std::cout << "CHYBA: Velikost " << n << " neni mocnina 2! Ukoncuji.\n";
                exit(1);
            }
        }
        else if (choice == 3) {
            std::cout << "\n--- VYBER SOUBORU ---\n";
            std::cout << "1. test_64.txt\n";
            std::cout << "2. test_128.txt\n";
            std::cout << "3. test_256.txt\n";
            std::cout << "4. test_512.txt\n";
            std::cout << "5. test_1024.txt\n";
            std::cout << "6. test_2048.txt\n";
            std::cout << "7. test_4096.txt\n";
            std::cout << "8. Zadat nazev rucne\n";
            std::cout << "0. Zpet\n";
            std::cout << "Vyberte soubor: ";
            
            int fChoice;
            std::string selectedFile = "";
            
            if (std::cin >> fChoice) {
                switch (fChoice) {
                    case 1: selectedFile = "test_64.txt"; break;
                    case 2: selectedFile = "test_128.txt"; break;
                    case 3: selectedFile = "test_256.txt"; break;
                    case 4: selectedFile = "test_512.txt"; break;
                    case 5: selectedFile = "test_1024.txt"; break;
                    case 6: selectedFile = "test_2048.txt"; break;
                    case 7: selectedFile = "test_4096.txt"; break;
                    case 8: 
                        std::cout << "Zadejte nazev souboru: ";
                        std::cin >> selectedFile;
                        break;
                    case 0: break; 
                    default:
                        std::cout << "CHYBA: Neznama volba souboru. Ukoncuji.\n";
                        exit(1);
                }
            } else {
                std::cout << "CHYBA: Neplatny vstup (cislo). Ukoncuji.\n";
                exit(1);
            }

            // Pokud byl vybran soubor (neni Zpet), zeptame se na algoritmus a spustime
            if (!selectedFile.empty()) {
                int algo = getAlgorithmChoice(); // Zde se zeptame na algoritmus
                processFile(selectedFile, algo);
                waitForEnter(); // Cekani na Enter
            }
        }
        else if (choice == 4) {
            printHelp();
            return; // Uspesny konec po helpu
        }
        else {
            std::cout << "CHYBA: Neznama volba menu. Ukoncuji.\n";
            exit(1);
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc == 1) {
        runInteractiveMode();
        return 0;
    }

    std::string arg = argv[1];

    if (arg == "--help" || arg == "-h") {
        printHelp();
        return 0;
    }
    else if (arg == "--bench") {
        runBenchmark(4);
        return 0;
    }
    else if (arg == "-n") {
        if (argc > 2) {
            try {
                int size = std::stoi(argv[2]);
                if (isPowerOfTwo(size)) {
                    runSingleTest(static_cast<size_t>(size), 4);
                    return 0;
                } else {
                    std::cerr << "Chyba: Rozmer musi byt mocnina 2.\n";
                    return 1;
                }
            } catch (...) {
                std::cerr << "Chyba: Ocekavano cislo.\n";
                return 1;
            }
        } else {
            std::cerr << "Chyba: Chybi hodnota pro prepinac -n.\n";
            return 1;
        }
    }
    else {
        // Pri spusteni pres argument souboru pouzijeme Vsechny algoritmy
        processFile(arg, 4);
        return 0;
    }
}