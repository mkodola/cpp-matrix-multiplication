#include "matrix.hpp"
#include <random>
#include <iomanip>
#include <thread>
#include <algorithm>
#include <future>
#include <stdexcept>
#include <iostream>
#include <cmath>

// Konstruktor
Matrix::Matrix(size_t rows, size_t cols) : rows(rows), cols(cols) {
    data.resize(rows * cols, 0.0);
}

// Přístup k prvkům
double& Matrix::at(size_t r, size_t c) {
    if (r >= rows || c >= cols) throw std::out_of_range("Index mimo rozsah");
    return data[r * cols + c];
}

const double& Matrix::at(size_t r, size_t c) const {
    if (r >= rows || c >= cols) throw std::out_of_range("Index mimo rozsah");
    return data[r * cols + c];
}

// Náhodná data
void Matrix::fillRandom() {
    static std::mt19937 mt{ std::random_device{}() };
    static std::uniform_real_distribution<> dist(-10.0, 10.0);
    for (auto& val : data) val = dist(mt);
}

//IMPLEMENTACE NAČTENÍ ZE SOUBORU
Matrix Matrix::loadFromStream(std::istream& in) {
    size_t r, c;
    // Čteme rozměry: řádky a sloupce
    if (!(in >> r >> c)) {
        throw std::runtime_error("Chyba čtení rozměrů nebo konec souboru");
    }
    
    Matrix m(r, c);
    // Čteme data
    for (size_t i = 0; i < r; ++i) {
        for (size_t j = 0; j < c; ++j) {
            if (!(in >> m.at(i, j))) {
                throw std::runtime_error("Chyba čtení dat matice");
            }
        }
    }
    return m;
}

// Operátory
Matrix Matrix::operator+(const Matrix& other) const {
    Matrix result(rows, cols);
    for (size_t i = 0; i < data.size(); ++i) result.data[i] = data[i] + other.data[i];
    return result;
}

Matrix Matrix::operator-(const Matrix& other) const {
    Matrix result(rows, cols);
    for (size_t i = 0; i < data.size(); ++i) result.data[i] = data[i] - other.data[i];
    return result;
}

bool Matrix::operator==(const Matrix& other) const {
    if (rows != other.rows || cols != other.cols) return false;
    for (size_t i = 0; i < data.size(); ++i) {
        if (std::abs(data[i] - other.data[i]) > 1e-5) return false;
    }
    return true;
}

// Algoritmy násobení
Matrix Matrix::multiplyNaive(const Matrix& other) const {
    Matrix result(rows, other.cols);
    for (size_t i = 0; i < rows; ++i) {
        for (size_t k = 0; k < cols; ++k) {
            double r = at(i, k);
            for (size_t j = 0; j < other.cols; ++j) result.at(i, j) += r * other.at(k, j);
        }
    }
    return result;
}

Matrix Matrix::multiplyParallel(const Matrix& other) const {
    Matrix result(rows, other.cols);
    unsigned int numThreads = std::thread::hardware_concurrency();
    if (numThreads == 0) numThreads = 4;
    
    std::vector<std::thread> threads;
    size_t rowsPerThread = rows / numThreads;

    auto worker = [&](size_t startRow, size_t endRow) {
        for (size_t i = startRow; i < endRow; ++i) {
            for (size_t k = 0; k < cols; ++k) {
                double r = at(i, k);
                for (size_t j = 0; j < other.cols; ++j) result.at(i, j) += r * other.at(k, j);
            }
        }
    };

    size_t startRow = 0;
    for (unsigned int t = 0; t < numThreads; ++t) {
        size_t endRow = (t == numThreads - 1) ? rows : startRow + rowsPerThread;
        threads.emplace_back(worker, startRow, endRow);
        startRow = endRow;
    }
    for (auto& t : threads) if (t.joinable()) t.join();
    return result;
}

// Strassen (pomocná rekurzivní funkce)
Matrix strassenRecursive(const Matrix& A, const Matrix& B) {
    size_t n = A.getRows();
    if (n <= 64) return A.multiplyNaive(B);
    
    size_t newSize = n / 2;
    Matrix A11(newSize, newSize), A12(newSize, newSize), A21(newSize, newSize), A22(newSize, newSize);
    Matrix B11(newSize, newSize), B12(newSize, newSize), B21(newSize, newSize), B22(newSize, newSize);

    for (size_t i = 0; i < newSize; i++) {
        for (size_t j = 0; j < newSize; j++) {
            A11.at(i, j) = A.at(i, j); A12.at(i, j) = A.at(i, j + newSize);
            A21.at(i, j) = A.at(i + newSize, j); A22.at(i, j) = A.at(i + newSize, j + newSize);
            B11.at(i, j) = B.at(i, j); B12.at(i, j) = B.at(i, j + newSize);
            B21.at(i, j) = B.at(i + newSize, j); B22.at(i, j) = B.at(i + newSize, j + newSize);
        }
    }
    
    Matrix M1 = strassenRecursive(A11 + A22, B11 + B22);
    Matrix M2 = strassenRecursive(A21 + A22, B11);
    Matrix M3 = strassenRecursive(A11, B12 - B22);
    Matrix M4 = strassenRecursive(A22, B21 - B11);
    Matrix M5 = strassenRecursive(A11 + A12, B22);
    Matrix M6 = strassenRecursive(A21 - A11, B11 + B12);
    Matrix M7 = strassenRecursive(A12 - A22, B21 + B22);
    
    Matrix C(n, n);
    Matrix C11 = M1 + M4 - M5 + M7; Matrix C12 = M3 + M5;
    Matrix C21 = M2 + M4; Matrix C22 = M1 - M2 + M3 + M6;
    
    for (size_t i = 0; i < newSize; i++) {
        for (size_t j = 0; j < newSize; j++) {
            C.at(i, j) = C11.at(i, j); C.at(i, j + newSize) = C12.at(i, j);
            C.at(i + newSize, j) = C21.at(i, j); C.at(i + newSize, j + newSize) = C22.at(i, j);
        }
    }
    return C;
}

Matrix Matrix::multiplyStrassen(const Matrix& other) const {
    // Pokud nejsou čtvercové nebo rozměr není správný, na Naivní
    if (rows != cols || other.rows != other.cols || rows != other.rows) return multiplyNaive(other);
    return strassenRecursive(*this, other);
}

void Matrix::print() const {
    std::cout << std::fixed << std::setprecision(2);
    for (size_t i = 0; i < rows; ++i) {
        for (size_t j = 0; j < cols; ++j) {
            std::cout << std::setw(6) << at(i, j) << " ";
        }
        std::cout << "\n";
    }
}