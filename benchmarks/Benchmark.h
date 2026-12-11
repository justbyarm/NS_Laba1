#pragma once

#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include "AVLTree.h"

inline void RunBenchmark(const std::string& path, int maximum) {
    if (maximum < 10000 || maximum > 100000000)
        throw std::invalid_argument("Количество элементов должно быть от 10000 до 100000000");
    std::ofstream out(path);
    if (!out) throw std::runtime_error("Не удалось открыть CSV-файл");
    out << "n,insert_ms,find_ms,remove_ms\n";
    using Clock = std::chrono::steady_clock;
    volatile int found = 0;
    for (int n = 10000; ; ) {
        AVLTree<int> tree;
        auto a = Clock::now();
        for (int i = 0; i < n; ++i) tree.Insert(i);
        auto b = Clock::now();
        for (int i = 0; i < n; ++i) if (tree.Contains(i)) ++found;
        auto c = Clock::now();
        for (int i = 0; i < n; ++i) tree.Remove(i);
        auto d = Clock::now();
        out << n << ',' << std::chrono::duration<double, std::milli>(b - a).count()
            << ',' << std::chrono::duration<double, std::milli>(c - b).count()
            << ',' << std::chrono::duration<double, std::milli>(d - c).count() << '\n';
        std::cout << "Выполнены замеры для " << n << " элементов\n";
        if (n == maximum) break;
        n = n > maximum / 10 ? maximum : n * 10;
    }
}
