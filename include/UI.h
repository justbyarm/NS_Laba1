#pragma once

#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <type_traits>
#include "AVLTree.h"
#include "Types.h"

// Конец файла завершает меню; ошибочный ввод можно повторить.
template <typename T>
bool Read(T& value) {
    if (std::cin >> value) return true;
    if (std::cin.eof()) throw std::runtime_error("Ввод завершён");
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cout << "Некорректный ввод\n";
    return false;
}

inline std::string ReadLine() {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::string line;
    if (!std::getline(std::cin, line)) throw std::runtime_error("Ввод завершён");
    return line;
}

template <typename T>
bool ReadKey(T& key) { return Read(key); }
inline bool ReadKey(Student& key) { return Read(key.id); }
inline bool ReadKey(Teacher& key) { return Read(key.id); }

template <typename T>
void ShowTree(const AVLTree<T>& tree) {
    std::cout << "Количество узлов: " << tree.GetCount() << ", высота: " << tree.GetHeight() << '\n';
    std::cout << tree.ToFormatString("{K}(L)[P]") << '\n';
}

template <typename T>
void ReadFormattedTree(AVLTree<T>& tree) {
    std::cout << "Формат, например {К}(Л)[П]: ";
    std::string format = ReadLine();
    std::cout << "Дерево в заданном формате (пустая строка очищает дерево): ";
    std::string text;
    if (!std::getline(std::cin, text)) throw std::runtime_error("Ввод завершён");
    tree.FromFormatString(text, format);
}

template <typename T>
void TreeMenu(const std::string& description, T (*map)(T), bool (*where)(T),
              T (*reduce)(T, T), T (*randomValue)()) {
    AVLTree<T> tree;
    while (true) {
        std::cout << '\n' << description << "\n"
            "1 Добавить   2 Удалить   3 Найти   4 Показать дерево\n"
            "5 Случайное заполнение   6 Преобразование (map)   7 Фильтрация (where)   8 Свёртка (reduce)\n"
            "9 Сохранить по формату   10 Прочитать по формату\n"
            "11 Извлечь поддерево   12 Проверить вхождение поддерева   13 Слияние\n"
            "14 Построить прошивку ЛКП   15 Обойти по прошивке   16 Снять прошивку\n"
            "17 Очистить дерево   18 Обход   0 Назад\n> ";
        int choice;
        if (!Read(choice)) continue;
        if (choice == 0) return;
        try {
            if (choice >= 1 && choice <= 3) {
                T value{};
                std::cout << (choice == 1 ? "Значение: " : "Ключ (для персоны — id): ");
                if (!(choice == 1 ? Read(value) : ReadKey(value))) continue;
                if (choice == 1) std::cout << (tree.Insert(value) ? "Элемент добавлен\n" : "Такой ключ уже есть\n");
                if (choice == 2) { tree.Remove(value); std::cout << "Элемент удалён\n"; }
                if (choice == 3) std::cout << tree.Find(value) << '\n';
            } else if (choice == 4) {
                ShowTree(tree);
            } else if (choice == 5) {
                int n;
                std::cout << "Количество попыток добавления (0..10000): ";
                if (!Read(n)) continue;
                if (n < 0 || n > 10000) throw std::invalid_argument("Количество должно быть от 0 до 10000");
                for (int i = 0; i < n; ++i) tree.Insert(randomValue());
                ShowTree(tree);
            } else if (choice == 6) {
                ShowTree(tree.Map(map));
            } else if (choice == 7) {
                ShowTree(tree.Where(where));
            } else if (choice == 8) {
                T start{};
                std::cout << "Начальное значение: ";
                if (Read(start)) std::cout << tree.Reduce(reduce, start) << '\n';
            } else if (choice == 9) {
                std::cout << "Формат, например {К}(Л)[П]: ";
                std::cout << tree.ToFormatString(ReadLine()) << '\n';
            } else if (choice == 10) {
                ReadFormattedTree(tree);
                ShowTree(tree);
            } else if (choice == 11) {
                T key{};
                std::cout << "Ключ корня поддерева: ";
                if (ReadKey(key)) ShowTree(tree.ExtractSubtree(key));
            } else if (choice == 12 || choice == 13) {
                AVLTree<T> other;
                std::cout << "Введите другое AVL-дерево.\n";
                ReadFormattedTree(other);
                if (choice == 12) std::cout << (tree.ContainsSubtree(other) ? "Да\n" : "Нет\n");
                else ShowTree(tree + other);
            } else if (choice == 14) {
                tree.Thread();
                std::cout << "Прошивка построена. Вставка и удаление снимают прошивку.\n";
            } else if (choice == 15) {
                tree.TraverseThreaded([](const T& value) { std::cout << value << ' '; });
                std::cout << '\n';
            } else if (choice == 16) {
                tree.Unthread();
            } else if (choice == 17) {
                tree.Clear();
            } else if (choice == 18) {
                std::cout << "Порядок обхода (КЛП, КПЛ, ЛПК, ЛКП, ПЛК, ПКЛ): ";
                std::string order;
                if (Read(order)) {
                    tree.Traverse(order, [](const T& value) { std::cout << value << ' '; });
                    std::cout << '\n';
                }
            } else {
                std::cout << "Неизвестная команда\n";
            }
        } catch (const std::exception& e) {
            if (std::cin.eof()) throw;
            std::cout << "Ошибка: " << e.what() << '\n';
        }
    }
}

template <typename T>
T AddNumbers(T a, T b) {
    if constexpr (std::is_integral<T>::value) {
        if ((b > 0 && a > std::numeric_limits<T>::max() - b) ||
            (b < 0 && a < std::numeric_limits<T>::lowest() - b))
            throw std::overflow_error("Переполнение целого числа");
    }
    T result = a + b;
    if (!std::isfinite(result)) throw std::overflow_error("Переполнение числа");
    return result;
}

template <typename T>
void NumberMenu() {
    TreeMenu<T>("Числа: map — x*2; where — x>0; reduce — сумма",
        [](T x) -> T { return AddNumbers(x, x); },
        [](T x) { return x > 0; },
        [](T x, T sum) -> T { return AddNumbers(x, sum); },
        []() -> T { return (std::rand() % 201 - 100) / T(2); });
}

template <typename T>
void PersonMenu(const std::string& field) {
    TreeMenu<T>("Персона: id фамилия имя отчество ДД.ММ.ГГГГ " + field +
                "; map — добавить 'a' к фамилии; where — чётный id; reduce — наименьший id",
        [](T p) { p.lastName += "a"; return p; },
        [](T p) { return p.id % 2 == 0; },
        [](T p, T best) { return p.id < best.id ? p : best; },
        []() {
            T p;
            std::istringstream in(std::to_string(std::rand() % 10000) +
                " Ivanov Ivan Ivanovich 01.01.2005 Group1");
            in >> p;
            return p;
        });
}
