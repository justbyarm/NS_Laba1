#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>
#include <random>
#include "AVLTree.h"
#include "Types.h"

// Проверяем также при Release-сборке.
template <typename Exception, typename Action>
void Throws(Action action) {
    bool caught = false;
    try { action(); }
    catch (const Exception&) { caught = true; }
    assert(caught);
}

std::string Ordered(const AVLTree<int>& tree) {
    std::ostringstream out;
    tree.Traverse("LKP", [&](int x) { out << x << ' '; });
    return out.str();
}

void CheckThreads(AVLTree<int>& tree) {
    std::string expected = Ordered(tree);
    tree.Thread();
    tree.Thread();
    std::ostringstream out;
    tree.TraverseThreaded([&](int x) { out << x << ' '; });
    assert(out.str() == expected);
    assert(Ordered(tree) == expected);
    AVLTree<int> copy(tree);
    assert(!copy.IsThreaded());
    assert(copy.ToFormatString("{K}(L)[P]") == tree.ToFormatString("{K}(L)[P]"));
    assert(tree.ContainsSubtree(copy));
    tree.Unthread();
    tree.Unthread();
    assert(Ordered(tree) == expected);
}

void TestBasic() {
    AVLTree<int> tree;
    assert(tree.IsEmpty() && tree.GetHeight() == 0);
    assert(!tree.Contains(1));
    Throws<std::invalid_argument>([&] { tree.Find(1); });
    Throws<std::invalid_argument>([&] { tree.Remove(1); });
    Throws<std::logic_error>([&] { tree.TraverseThreaded([](int) {}); });
    CheckThreads(tree);
    tree.Insert(2);
    assert(!tree.Insert(2));
    assert(tree.GetCount() == 1 && tree.Find(2) == 2);
    CheckThreads(tree);
    tree.Thread();
    tree.Insert(1);
    assert(!tree.IsThreaded());
    tree.Insert(3);
    tree.Thread();
    tree.Remove(2);
    assert(!tree.IsThreaded());
    assert(Ordered(tree) == "1 3 ");
    tree.Thread();
    tree.Remove(1);
    tree.Remove(3);
    assert(tree.IsEmpty());
    tree.Thread();
    tree.Clear();
    assert(!tree.IsThreaded());
}

void TestRotationsAndTraversal() {
    int orders[4][3] = {{3,2,1}, {1,2,3}, {3,1,2}, {1,3,2}};
    for (const auto& order : orders) {
        AVLTree<int> tree;
        for (int x : order) tree.Insert(x);
        assert(tree.GetHeight() == 2);
        assert(tree.ToFormatString("{К}(Л)[П]") == "{2}({1})[{3}]");
        CheckThreads(tree);
    }
    AVLTree<int> tree;
    tree.FromFormatString("{2}({1})[{3}]", "{K}(L)[P]");
    const char* orders6[] = {"KLP", "KPL", "LPK", "LKP", "PLK", "PKL"};
    const char* expected[] = {"213", "231", "132", "123", "312", "321"};
    for (int i = 0; i < 6; ++i) {
        std::string text;
        tree.Traverse(orders6[i], [&](int x) { text += std::to_string(x); });
        assert(text == expected[i]);
    }
    Throws<std::invalid_argument>([&] { tree.Traverse("KKP", [](int) {}); });
    Throws<std::invalid_argument>([&] { tree.ToFormatString("{K}(K)[P]"); });
    Throws<std::invalid_argument>([&] { tree.ToFormatString("KLP"); });
    Throws<std::invalid_argument>([&] { tree.ToFormatString("aKb(L)[P]"); });
}

void TestOperations() {
    AVLTree<int> tree;
    tree.FromFormatString("{20}({10}({5})[{15}])[{30}]", "{K}(L)[P]");
    tree.Thread();
    auto copy = tree;
    copy.Remove(20);
    assert(tree.Contains(20) && !copy.Contains(20));
    copy = tree;
    const AVLTree<int>& same = copy;
    copy = same;
    assert(copy.ToFormatString("{K}(L)[P]") == tree.ToFormatString("{K}(L)[P]"));
    auto mapped = tree.Map([](int x) { return -x; });
    assert(Ordered(mapped) == "-30 -20 -15 -10 -5 ");
    auto one = tree.Map([](int) { return 1; });
    assert(one.GetCount() == 1);
    auto even = tree.Where([](int x) { return x % 2 == 0; });
    assert(Ordered(even) == "10 20 30 ");
    assert(tree.Reduce([](int x, int sum) { return x + sum; }, 0) == 80);
    AVLTree<int> sample;
    sample.FromFormatString("{2}({1})[{3}]", "{K}(L)[P]");
    assert(sample.Reduce([](int x, int c) { return 2*x + 3*c; }, 4) == 144);
    // В арифметическом примере ТЗ опечатка: правильный результат 144.
    Throws<std::invalid_argument>([&] { tree.Map(nullptr); });
    Throws<std::invalid_argument>([&] { tree.Where(nullptr); });
    Throws<std::invalid_argument>([&] { tree.Reduce(nullptr, 0); });
    auto sub = tree.ExtractSubtree(10);
    assert(sub.ToFormatString("{K}(L)[P]") == "{10}({5})[{15}]" && tree.GetCount() == 5);
    assert(tree.ContainsSubtree(sub));
    sub.Remove(5);
    assert(!tree.ContainsSubtree(sub));
    AVLTree<int> empty;
    assert(tree.ContainsSubtree(empty));
    Throws<std::invalid_argument>([&] { tree.ExtractSubtree(99); });
    auto merged = tree + sub;
    assert(merged == tree);
    sub.Insert(100);
    assert((tree + sub).Contains(100));
    assert(tree != sub);
    AVLTree<int> assigned;
    assigned.Insert(99);
    assigned.Thread();
    assigned = tree;
    assert(assigned == tree && !assigned.IsThreaded());
}

void TestStringsAndTypes() {
    AVLTree<double> real;
    real.Insert(1.2345678901234567);
    real.Insert(-0.12345678901234567);
    AVLTree<double> restored;
    restored.FromFormatString(real.ToFormatString("{K}(L)[P]"), "{K}(L)[P]");
    assert(restored == real);
    AVLTree<std::string> words;
    words.FromFormatString("{pear}({apple})[{plum}]", "{K}(L)[P]");
    assert(words.Find("apple") == "apple");
    AVLTree<Complex> complex;
    complex.FromFormatString("{(3,4)}({(1,2)})[{(4,3)}]", "{K}(L)[P]");
    AVLTree<Complex> complexCopy;
    complexCopy.FromFormatString(complex.ToFormatString("{K}(L)[P]"), "{K}(L)[P]");
    assert(complex == complexCopy);
    Throws<std::invalid_argument>([&] { complex.FromFormatString("{(1;2)}", "{K}(L)[P]"); });
    AVLTree<Student> students;
    students.FromFormatString("{2 Ivanov Ivan Ivanovich 01.01.2005 B25}({1 Petrov Petr Petrovich 02.02.2004 B24})", "{K}(L)[P]");
    Student key;
    key.id = 1;
    assert(students.Find(key).lastName == "Petrov");
    AVLTree<Student> studentCopy;
    studentCopy.FromFormatString(students.ToFormatString("{K}(L)[P]"), "{K}(L)[P]");
    assert(studentCopy == students);
    assert(studentCopy.ToFormatString("{K}(L)[P]") == students.ToFormatString("{K}(L)[P]"));
    AVLTree<Teacher> teachers;
    teachers.FromFormatString("{1 Ivanov Ivan Ivanovich 01.01.1970 Math}", "{K}(L)[P]");
    Teacher teacher;
    teacher.id = 1;
    assert(teachers.Find(teacher).department == "Math");
    AVLTree<Function> functions;
    functions.FromFormatString("{2}({1})[{3}]", "{K}(L)[P]");
    Function f;
    f.id = 2;
    assert(functions.Find(f).pointer(5) == 25);
    Throws<std::invalid_argument>([&] { functions.FromFormatString("{4}", "{K}(L)[P]"); });
}

void TestFormattedReading() {
    AVLTree<int> tree;
    tree.FromFormatString("{20}({10}({5})[{15}])[{30}({25})[{40}]]", "{K}(L)[P]");
    const char* formats[] = {"{K}(L)[P]", "{K}[P](L)", "(L)[P]{K}",
                             "(L){K}[P]", "[P](L){K}", "[P]{K}(L)",
                             "<К>{Л}[П]", "{K](L)[P}"};
    for (const char* format : formats) {
        AVLTree<int> restored;
        restored.FromFormatString(tree.ToFormatString(format), format);
        assert(restored.ToFormatString("{K}(L)[P]") == tree.ToFormatString("{K}(L)[P]"));
        restored.Thread();
        restored.FromFormatString(tree.ToFormatString(format), format);
        assert(!restored.IsThreaded());
    }
    for (const char* bad : {"{2}({3})[{1}]", "{1}[{2}[{3}]]", "{2}({1})!", "{x}", "{}"}) {
        Throws<std::invalid_argument>([&] { tree.FromFormatString(bad, "{K}(L)[P]"); });
        assert(tree.GetCount() == 7);
    }
    Throws<std::invalid_argument>([&] { tree.FromFormatString("{1}", "{K}{L}[P]"); });
    AVLTree<Complex> complex;
    complex.FromFormatString("{(3,4)}({(1,2)})[{(4,3)}]", "{K}(L)[P]");
    AVLTree<Complex> complexCopy;
    complexCopy.FromFormatString(complex.ToFormatString("(K){L}[P]"), "(K){L}[P]");
    assert(complexCopy.ToFormatString("{K}(L)[P]") == complex.ToFormatString("{K}(L)[P]"));
    AVLTree<Student> students;
    students.FromFormatString("{1 Ivanov Ivan Ivanovich 01.01.2005 B25}", "{K}(L)[P]");
    AVLTree<Student> studentCopy;
    studentCopy.FromFormatString(students.ToFormatString("{K}(L)[P]"), "{K}(L)[P]");
    assert(studentCopy.ToFormatString("{K}(L)[P]") == students.ToFormatString("{K}(L)[P]"));
    AVLTree<std::string> words;
    words.FromFormatString("{pear}({apple})[{plum}]", "{K}(L)[P]");
    assert(words.ToFormatString("{K}(L)[P]") == "{pear}({apple})[{plum}]");
    std::ostringstream printed;
    printed << tree;
    assert(printed.str() == tree.ToFormatString("{K}(L)[P]"));
    const std::string original = tree.ToFormatString("{K}(L)[P]");
    tree.Thread();
    Throws<std::invalid_argument>([&] { tree.FromFormatString("{1}[{1}]", "{K}(L)[P]"); });
    assert(tree.IsThreaded());
    assert(tree.ToFormatString("{K}(L)[P]") == original);
    tree.FromFormatString("", "{K}(L)[P]");
    assert(tree.IsEmpty());
}

void TestRandomChanges() {
    std::mt19937 random(42);
    bool present[128] = {};
    AVLTree<int> tree;
    for (int step = 0; step < 3000; ++step) {
        int key = random() % 128;
        if (random() % 2) {
            assert(tree.Insert(key) == !present[key]);
            present[key] = true;
        } else if (present[key]) {
            tree.Remove(key);
            present[key] = false;
        } else {
            Throws<std::invalid_argument>([&] { tree.Remove(key); });
        }
        int count = 0;
        for (int i = 0; i < 128; ++i) {
            assert(tree.Contains(i) == present[i]);
            count += present[i];
        }
        assert(tree.GetCount() == count);
        // Парсер независимо проверяет порядок ключей и баланс каждого узла.
        AVLTree<int> restored;
        restored.FromFormatString(tree.ToFormatString("{K}(L)[P]"), "{K}(L)[P]");
        assert(restored.GetHeight() == tree.GetHeight());
        assert(restored.ToFormatString("{K}(L)[P]") == tree.ToFormatString("{K}(L)[P]"));
        if (step % 37 == 0) { CheckThreads(tree); tree.Thread(); }
    }
    AVLTree<int> large;
    for (int i = 0; i < 10000; ++i) large.Insert(i);
    assert(large.GetHeight() <= 20);
    for (int i = 0; i < 10000; ++i) large.Remove(i);
    assert(large.IsEmpty());
}

int main() {
    TestBasic();
    TestRotationsAndTraversal();
    TestOperations();
    TestStringsAndTypes();
    TestFormattedReading();
    TestRandomChanges();
    std::cout << "All tests passed\n";
}
