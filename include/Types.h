#pragma once

#include <cmath>
#include <iostream>
#include <string>

struct Complex {
    double re = 0;
    double im = 0;

    Complex() = default;
    Complex(double re, double im) : re(re), im(im) {}

    double Abs() const { return std::hypot(re, im); }
    Complex operator+(const Complex& b) const { return {re + b.re, im + b.im}; }
    Complex operator*(const Complex& b) const {
        return {re * b.re - im * b.im, re * b.im + im * b.re};
    }
    bool operator<(const Complex& b) const {
        if (Abs() != b.Abs()) return Abs() < b.Abs();
        if (re != b.re) return re < b.re;
        return im < b.im;
    }
};

inline std::ostream& operator<<(std::ostream& out, const Complex& c) {
    return out << '(' << c.re << ',' << c.im << ')';
}

inline std::istream& operator>>(std::istream& in, Complex& c) {
    char open = 0, comma = 0, close = 0;
    double re = 0, im = 0;
    if (in >> open >> re >> comma >> im >> close) {
        if (open == '(' && comma == ',' && close == ')') c = {re, im};
        else in.setstate(std::ios::failbit);
    }
    return in;
}

struct Person {
    int id = 0;
    std::string lastName;
    std::string firstName;
    std::string middleName;
    std::string birthDate; // ДД.ММ.ГГГГ

    bool operator<(const Person& other) const { return id < other.id; }
};

struct Student : Person {
    std::string group;
};

struct Teacher : Person {
    std::string department;
};

inline std::ostream& WritePerson(std::ostream& out, const Person& p) {
    return out << p.id << ' ' << p.lastName << ' ' << p.firstName << ' '
               << p.middleName << ' ' << p.birthDate;
}

inline std::istream& ReadPerson(std::istream& in, Person& p) {
    in >> p.id >> p.lastName >> p.firstName >> p.middleName >> p.birthDate;
    if (p.id < 0) in.setstate(std::ios::failbit);
    return in;
}

inline std::ostream& operator<<(std::ostream& out, const Student& s) {
    return WritePerson(out, s) << ' ' << s.group;
}
inline std::istream& operator>>(std::istream& in, Student& s) {
    return ReadPerson(in, s) >> s.group;
}
inline std::ostream& operator<<(std::ostream& out, const Teacher& t) {
    return WritePerson(out, t) << ' ' << t.department;
}
inline std::istream& operator>>(std::istream& in, Teacher& t) {
    return ReadPerson(in, t) >> t.department;
}

// Функции сравниваются и сохраняются по номеру, а не по адресу в памяти.
struct Function {
    int id = 1;
    int (*pointer)(int) = Increment;

    static int Increment(int x) { return x + 1; }
    static int Square(int x) { return x * x; }
    static int Negate(int x) { return -x; }

    bool operator<(const Function& other) const { return id < other.id; }
};

inline std::ostream& operator<<(std::ostream& out, const Function& f) {
    return out << f.id;
}
inline std::istream& operator>>(std::istream& in, Function& f) {
    int id = 0;
    if (in >> id) {
        int (*functions[])(int) = {Function::Increment, Function::Square, Function::Negate};
        if (id < 1 || id > 3) in.setstate(std::ios::failbit);
        else f = {id, functions[id - 1]};
    }
    return in;
}
