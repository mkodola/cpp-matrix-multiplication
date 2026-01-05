#ifndef MATRIX_HPP
#define MATRIX_HPP

#include <vector>
#include <cstddef> // size_t
#include <iostream> // std::istream

class Matrix {
private:
    size_t rows;
    size_t cols;
    std::vector<double> data;

public:
    Matrix(size_t rows, size_t cols);

    double& at(size_t r, size_t c);
    const double& at(size_t r, size_t c) const;

    size_t getRows() const { return rows; }
    size_t getCols() const { return cols; }

    void fillRandom();
    void print() const;
    static Matrix loadFromStream(std::istream& in);

    Matrix multiplyNaive(const Matrix& other) const;
    Matrix multiplyParallel(const Matrix& other) const;
    Matrix multiplyStrassen(const Matrix& other) const;

    Matrix operator+(const Matrix& other) const;
    Matrix operator-(const Matrix& other) const;
    bool operator==(const Matrix& other) const;
};

#endif