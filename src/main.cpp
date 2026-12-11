#include <ctime>
#include "UI.h"
#include "Benchmark.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    try {
        if (argc == 4 && std::string(argv[1]) == "--benchmark") {
            RunBenchmark(argv[3], std::stoi(argv[2]));
            return 0;
        }
        for (;;) {
            std::cout << "\nAVL-ДЕРЕВО\n1 Целые числа   2 Вещественные числа   3 Комплексные числа   4 Строки\n"
                         "5 Студенты   6 Преподаватели   7 Функции   8 Замеры времени   0 Выход\n> ";
            int choice;
            if (!Read(choice)) continue;
            if (choice == 0) return 0;
            if (choice == 1) NumberMenu<int>();
            else if (choice == 2) NumberMenu<double>();
            else if (choice == 3)
                TreeMenu<Complex>("Комплексные числа (re,im): map — x*i; where — |x|>2; reduce — сумма",
                    [](Complex x) { return x * Complex(0, 1); },
                    [](Complex x) { return x.Abs() > 2; },
                    [](Complex x, Complex sum) { return x + sum; },
                    []() { return Complex(std::rand() % 21 - 10, std::rand() % 21 - 10); });
            else if (choice == 4)
                TreeMenu<std::string>("Слова: map — x+x; where — длина в байтах >3; reduce — склеивание",
                    [](std::string x) { return x + x; },
                    [](std::string x) { return x.size() > 3; },
                    [](std::string x, std::string sum) { return sum + x; },
                    []() { return "word" + std::to_string(std::rand() % 1000); });
            else if (choice == 5) PersonMenu<Student>("группа");
            else if (choice == 6) PersonMenu<Teacher>("кафедра");
            else if (choice == 7)
                TreeMenu<Function>("Номер функции: 1 — x+1, 2 — x*x, 3 — -x; map — без изменений; where — f(2)>0; reduce — наибольшее f(2)",
                    [](Function f) { return f; },
                    [](Function f) { return f.pointer(2) > 0; },
                    [](Function f, Function best) { return f.pointer(2) > best.pointer(2) ? f : best; },
                    []() {
                        Function f;
                        std::istringstream in(std::to_string(1 + std::rand() % 3));
                        in >> f;
                        return f;
                    });
            else if (choice == 8) {
                int maximum;
                std::cout << "Максимальное количество элементов (10000..100000000): ";
                if (Read(maximum)) RunBenchmark("benchmark.csv", maximum);
            } else std::cout << "Неизвестная команда\n";
        }
    } catch (const std::exception& e) {
        if (std::cin.eof()) return 0;
        std::cerr << e.what() << '\n';
        return 1;
    }
}
