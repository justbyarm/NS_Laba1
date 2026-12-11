#pragma once

#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include "AVLNode.h"

template <typename T>
class AVLTree {
    AVLNode<T>* root = nullptr;
    int count = 0;
    bool threaded = false;

    // Нить не является правым поддеревом.
    AVLNode<T>* Right(const AVLNode<T>* node) const {
        return node->rightThread ? nullptr : node->right;
    }

    int Height(const AVLNode<T>* node) const {
        return node ? node->height : 0;
    }

    void UpdateHeight(AVLNode<T>* node) {
        int left = Height(node->left);
        int right = Height(Right(node));
        node->height = 1 + (left > right ? left : right);
    }

    int BalanceFactor(const AVLNode<T>* node) const {
        return Height(node->left) - Height(Right(node));
    }

    AVLNode<T>* RotateRight(AVLNode<T>* node) {
        AVLNode<T>* top = node->left;
        node->left = top->right;
        top->right = node;
        UpdateHeight(node);
        UpdateHeight(top);
        return top;
    }

    AVLNode<T>* RotateLeft(AVLNode<T>* node) {
        AVLNode<T>* top = node->right;
        node->right = top->left;
        top->left = node;
        UpdateHeight(node);
        UpdateHeight(top);
        return top;
    }

    AVLNode<T>* Balance(AVLNode<T>* node) {
        UpdateHeight(node);
        int factor = BalanceFactor(node);

        if (factor > 1) {
            if (BalanceFactor(node->left) < 0)
                node->left = RotateLeft(node->left);
            return RotateRight(node);
        }

        if (factor < -1) {
            if (BalanceFactor(node->right) > 0)
                node->right = RotateRight(node->right);
            return RotateLeft(node);
        }

        return node;
    }

    AVLNode<T>* InsertNode(AVLNode<T>* node, const T& value, bool& added) {
        if (!node) {
            AVLNode<T>* created = new AVLNode<T>(value);
            added = true;
            return created;
        }

        if (value < node->value)
            node->left = InsertNode(node->left, value, added);
        else if (node->value < value)
            node->right = InsertNode(node->right, value, added);

        return Balance(node);
    }

    AVLNode<T>* Minimum(AVLNode<T>* node) const {
        while (node && node->left)
            node = node->left;
        return node;
    }

    AVLNode<T>* RemoveNode(AVLNode<T>* node, const T& value) {
        if (!node)
            throw std::invalid_argument("Элемент не найден");

        if (value < node->value) {
            node->left = RemoveNode(node->left, value);
        } else if (node->value < value) {
            node->right = RemoveNode(node->right, value);
        } else {
            if (!node->left || !node->right) {
                AVLNode<T>* child = node->left ? node->left : node->right;
                delete node;
                return child;
            }

            T next = Minimum(node->right)->value;
            node->value = next;
            node->right = RemoveNode(node->right, next);
        }

        return Balance(node);
    }

    AVLNode<T>* FindNode(AVLNode<T>* node, const T& value) const {
        while (node) {
            if (value < node->value)
                node = node->left;
            else if (node->value < value)
                node = Right(node);
            else
                return node;
        }
        return nullptr;
    }

    void DeleteNode(AVLNode<T>* node) const {
        if (!node) return;
        DeleteNode(node->left);
        DeleteNode(Right(node));
        delete node;
    }

    AVLNode<T>* CopyNode(const AVLNode<T>* node) const {
        if (!node) return nullptr;

        AVLNode<T>* copy = new AVLNode<T>(node->value);
        try {
            copy->height = node->height;
            copy->left = CopyNode(node->left);
            copy->right = CopyNode(Right(node));
        } catch (...) {
            DeleteNode(copy);
            throw;
        }

        return copy;
    }

    // Общий обход для операций над значениями. Прошивку он не использует.
    template <typename Action>
    void Visit(const AVLNode<T>* node, const std::string& order,
               Action& action) const {
        if (!node) return;

        for (char part : order) {
            if (part == 'K') action(node->value);
            else if (part == 'L') Visit(node->left, order, action);
            else Visit(Right(node), order, action);
        }
    }

    std::string Normalize(std::string text) const {
        const std::string russian[] = {"К", "Л", "П"};
        const char latin[] = {'K', 'L', 'P'};

        for (int i = 0; i < 3; ++i) {
            std::size_t pos = text.find(russian[i]);
            while (pos != std::string::npos) {
                text.replace(pos, russian[i].size(), 1, latin[i]);
                pos = text.find(russian[i], pos + 1);
            }
        }

        return text;
    }

    void CheckOrder(const std::string& order) const {
        if (order.size() != 3 || order.find('K') == std::string::npos ||
            order.find('L') == std::string::npos || order.find('P') == std::string::npos)
            throw std::invalid_argument("Порядок обхода должен содержать К, Л и П ровно по одному разу");
    }

    void FormatNode(const AVLNode<T>* node, const std::string& format,
                    std::ostream& out) const {
        if (!node) return;

        for (int i = 0; i < 9; i += 3) {
            char part = format[i + 1];
            const AVLNode<T>* child = part == 'L' ? node->left : Right(node);

            if (part == 'K' || child) {
                out << format[i];
                if (part == 'K') out << node->value;
                else FormatNode(child, format, out);
                out << format[i + 2];
            }
        }
    }

    void CheckFormat(const std::string& format) const {
        if (format.size() != 9)
            throw std::invalid_argument("Ожидается формат из трёх блоков, например {К}(Л)[П]");

        CheckOrder(std::string{format[1], format[4], format[7]});

        for (int i = 0; i < 9; i += 3) {
            if (std::string("{([<").find(format[i]) == std::string::npos ||
                std::string("})]>").find(format[i + 2]) == std::string::npos)
                throw std::invalid_argument("Некорректные разделители формата");

            for (int j = 0; j < i; j += 3)
                if (format[i] == format[j])
                    throw std::invalid_argument("Открывающие разделители должны различаться");
        }
    }

    void Expect(const std::string& text, std::size_t& pos, char expected) {
        if (pos == text.size() || text[pos] != expected)
            throw std::invalid_argument("Структура строки не соответствует формату дерева");
        ++pos;
    }

    T ReadFormattedValue(const std::string& text, std::size_t& pos, char close) {
        // Несколько попыток нужны, например, для числа (3,4) внутри (K).
        for (std::size_t end = text.find(close, pos); end != std::string::npos;
             end = text.find(close, end + 1)) {
            std::istringstream in(text.substr(pos, end - pos));
            T value{};

            if (in >> value) {
                in >> std::ws;
                if (in.eof()) {
                    pos = end;
                    return value;
                }
            }
        }

        throw std::invalid_argument("Не удалось прочитать значение узла");
    }

    AVLNode<T>* ReadFormatNode(const std::string& text, std::size_t& pos,
                               const std::string& format) {
        AVLNode<T>* node = new AVLNode<T>(T{});

        try {
            for (int i = 0; i < 9; i += 3) {
                char part = format[i + 1];

                if (part != 'K' && (pos == text.size() || text[pos] != format[i]))
                    continue;

                Expect(text, pos, format[i]);

                if (part == 'K')
                    node->value = ReadFormattedValue(text, pos, format[i + 2]);
                else if (part == 'L')
                    node->left = ReadFormatNode(text, pos, format);
                else
                    node->right = ReadFormatNode(text, pos, format);

                Expect(text, pos, format[i + 2]);
            }

            UpdateHeight(node);
        } catch (...) {
            DeleteNode(node);
            throw;
        }

        return node;
    }

    void Validate(const AVLNode<T>* node, const T* lower, const T* upper) {
        if (!node) return;

        if ((lower && !(*lower < node->value)) || (upper && !(node->value < *upper)) ||
            BalanceFactor(node) < -1 || BalanceFactor(node) > 1)
            throw std::invalid_argument("Ожидается AVL-дерево поиска без повторяющихся ключей");

        Validate(node->left, lower, &node->value);
        Validate(Right(node), &node->value, upper);
    }

    bool Same(const AVLNode<T>* a, const AVLNode<T>* b) const {
        if (!a || !b) return a == b;

        return !(a->value < b->value) && !(b->value < a->value) &&
               Same(a->left, b->left) && Same(Right(a), Right(b));
    }

    int CountNodes(const AVLNode<T>* node) const {
        return node ? 1 + CountNodes(node->left) + CountNodes(Right(node)) : 0;
    }

    void ThreadNode(AVLNode<T>* node, AVLNode<T>*& previous) {
        if (!node) return;

        ThreadNode(node->left, previous);

        if (previous && !previous->right) {
            previous->right = node;
            previous->rightThread = true;
        }

        previous = node;
        ThreadNode(node->right, previous);
    }

    void UnthreadNode(AVLNode<T>* node) {
        if (!node) return;

        UnthreadNode(node->left);

        if (node->rightThread) {
            node->right = nullptr;
            node->rightThread = false;
        } else {
            UnthreadNode(node->right);
        }
    }

public:
    AVLTree() = default;

    AVLTree(const AVLTree& other)
            : root(CopyNode(other.root)), count(other.count) {}

    AVLTree& operator=(const AVLTree& other) {
        if (this != &other) {
            AVLTree copy(other);
            std::swap(root, copy.root);
            std::swap(count, copy.count);
            std::swap(threaded, copy.threaded);
        }
        return *this;
    }

    ~AVLTree() { DeleteNode(root); }

    bool Insert(const T& value) {
        Unthread();
        bool added = false;
        root = InsertNode(root, value, added);
        if (added) ++count;
        return added;
    }

    void Remove(const T& value) {
        Unthread();
        root = RemoveNode(root, value);
        --count;
    }

    bool Contains(const T& value) const {
        return FindNode(root, value) != nullptr;
    }

    const T& Find(const T& value) const {
        AVLNode<T>* node = FindNode(root, value);
        if (!node) throw std::invalid_argument("Элемент не найден");
        return node->value;
    }

    int GetCount() const { return count; }
    int GetHeight() const { return Height(root); }
    bool IsEmpty() const { return count == 0; }
    bool IsThreaded() const { return threaded; }

    void Clear() {
        DeleteNode(root);
        root = nullptr;
        count = 0;
        threaded = false;
    }

    template <typename Action>
    void Traverse(std::string order, Action action) const {
        order = Normalize(order);
        CheckOrder(order);
        Visit(root, order, action);
    }

    AVLTree Map(T (*function)(T)) const {
        if (!function) throw std::invalid_argument("Не задана функция");

        AVLTree result;
        Traverse("LKP", [&](const T& value) {
            result.Insert(function(value));
        });
        return result;
    }

    AVLTree Where(bool (*predicate)(T)) const {
        if (!predicate)
            throw std::invalid_argument("Не задано условие фильтрации");

        AVLTree result;
        Traverse("LKP", [&](const T& value) {
            if (predicate(value)) result.Insert(value);
        });
        return result;
    }

    T Reduce(T (*function)(T, T), T start) const {
        if (!function) throw std::invalid_argument("Не задана функция");

        Traverse("LKP", [&](const T& value) {
            start = function(value, start);
        });
        return start;
    }

    std::string ToFormatString(std::string format) const {
        format = Normalize(format);
        CheckFormat(format);

        std::ostringstream out;
        out << std::setprecision(std::numeric_limits<double>::max_digits10);
        FormatNode(root, format, out);
        return out.str();
    }

    void FromFormatString(const std::string& text, std::string format) {
        format = Normalize(format);
        CheckFormat(format);

        AVLTree result;
        std::size_t pos = 0;
        if (!text.empty()) result.root = ReadFormatNode(text, pos, format);

        if (pos != text.size())
            throw std::invalid_argument("Лишние символы после описания дерева");

        Validate(result.root, nullptr, nullptr);
        result.count = CountNodes(result.root);
        *this = result;
    }

    AVLTree ExtractSubtree(const T& value) const {
        AVLNode<T>* node = FindNode(root, value);
        if (!node) throw std::invalid_argument("Элемент не найден");

        AVLTree result;
        result.root = CopyNode(node);
        result.count = CountNodes(result.root);
        return result;
    }

    bool ContainsSubtree(const AVLTree& other) const {
        return !other.root || Same(FindNode(root, other.root->value), other.root);
    }

    AVLTree operator+(const AVLTree& other) const {
        AVLTree result(*this);
        other.Traverse("KLP", [&](const T& value) {
            result.Insert(value);
        });
        return result;
    }

    bool operator==(const AVLTree& other) const {
        if (count != other.count) return false;

        bool equal = true;
        Traverse("LKP", [&](const T& value) {
            if (!other.Contains(value)) equal = false;
        });
        return equal;
    }

    bool operator!=(const AVLTree& other) const {
        return !(*this == other);
    }

    void Thread() {
        if (threaded) return;

        AVLNode<T>* previous = nullptr;
        ThreadNode(root, previous);
        if (previous) previous->rightThread = true;
        threaded = true;
    }

    void Unthread() {
        if (!threaded) return;
        UnthreadNode(root);
        threaded = false;
    }

    // Переход по нитям: без рекурсии, стека и поиска от корня.
    template <typename Action>
    void TraverseThreaded(Action action) const {
        if (!threaded)
            throw std::logic_error("Сначала постройте прошивку");

        const AVLNode<T>* node = Minimum(root);
        while (node) {
            action(node->value);
            node = node->rightThread ? node->right : Minimum(node->right);
        }
    }
};

template <typename T>
std::ostream& operator<<(std::ostream& out, const AVLTree<T>& tree) {
    return out << tree.ToFormatString("{K}(L)[P]");
}