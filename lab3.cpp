#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <iomanip>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#endif

//=============================================================================
// Задание 1. Арифметические выражения
//=============================================================================

// Интерфейс логирования
class ILoggable {
public:
    virtual void logToScreen() const = 0;
    virtual void logToFile(const std::string& filename) const = 0;
    virtual ~ILoggable() = default;
};

// Интерфейс перемешивания
class IShuffle {
public:
    virtual void shuffle() = 0;
    virtual void shuffle(size_t i, size_t j) = 0;
    virtual ~IShuffle() = default;
};

// Абстрактный класс ExpressionEvaluator
class ExpressionEvaluator : public ILoggable {
protected:
    double* operands;
    size_t size;
public:
    ExpressionEvaluator() : size(20) {
        operands = new double[size]();
    }
    ExpressionEvaluator(size_t n) : size(n) {
        operands = new double[size]();
    }
    virtual ~ExpressionEvaluator() {
        delete[] operands;
    }
    void setOperand(size_t pos, double value) {
        if (pos < size) operands[pos] = value;
    }
    void setOperands(double ops[], size_t n) {
        if (n > size) n = size;
        for (size_t i = 0; i < n; ++i)
            operands[i] = ops[i];
    }
    virtual double calculate() const = 0;
    virtual std::string getExpressionString() const = 0;

    void logToScreen() const override {
        std::cout << getExpressionString() << std::endl;
    }
    void logToFile(const std::string& filename) const override {
        std::ofstream file(filename, std::ios::app);
        if (file.is_open()) {
            file << getExpressionString() << std::endl;
            file.close();
        }
        else {
            std::cerr << "Не удалось открыть файл " << filename << std::endl;
        }
    }
    size_t getSize() const { return size; }
    double getOperand(size_t idx) const {
        if (idx < size) return operands[idx];
        return 0.0;
    }
};

// Вспомогательная функция форматирования (отрицательные числа в скобках)
static std::string formatOperand(double value) {
    std::ostringstream oss;
    if (value < 0)
        oss << "(" << value << ")";
    else
        oss << value;
    return oss.str();
}

// 1. Summator
class Summator : public ExpressionEvaluator {
public:
    using ExpressionEvaluator::ExpressionEvaluator;
    double calculate() const override {
        double sum = 0.0;
        for (size_t i = 0; i < size; ++i) sum += operands[i];
        return sum;
    }
    std::string getExpressionString() const override {
        std::string expr = "[" + std::to_string(size) + "]\n";
        for (size_t i = 0; i < size; ++i) {
            if (i > 0) expr += " + ";
            expr += formatOperand(operands[i]);
        }
        return expr;
    }
};

// 2. Subtractor (порядок важен)
class Subtractor : public ExpressionEvaluator, public IShuffle {
public:
    using ExpressionEvaluator::ExpressionEvaluator;
    double calculate() const override {
        if (size == 0) return 0.0;
        double result = operands[0];
        for (size_t i = 1; i < size; ++i) result -= operands[i];
        return result;
    }
    std::string getExpressionString() const override {
        std::string expr = "[" + std::to_string(size) + "]\n" + formatOperand(operands[0]);
        for (size_t i = 1; i < size; ++i) {
            expr += " - " + formatOperand(operands[i]);
        }
        return expr;
    }
    void shuffle() override {
        if (size >= 2) std::swap(operands[0], operands[size - 1]);
    }
    void shuffle(size_t i, size_t j) override {
        if (i < size && j < size) std::swap(operands[i], operands[j]);
    }
};

// 3. Multiplier
class Multiplier : public ExpressionEvaluator {
public:
    using ExpressionEvaluator::ExpressionEvaluator;
    double calculate() const override {
        double prod = 1.0;
        for (size_t i = 0; i < size; ++i) prod *= operands[i];
        return prod;
    }
    std::string getExpressionString() const override {
        std::string expr = "[" + std::to_string(size) + "]\n";
        for (size_t i = 0; i < size; ++i) {
            if (i > 0) expr += " * ";
            expr += formatOperand(operands[i]);
        }
        return expr;
    }
};

// 4. Divisor (порядок важен)
class Divisor : public ExpressionEvaluator, public IShuffle {
public:
    using ExpressionEvaluator::ExpressionEvaluator;
    double calculate() const override {
        for (size_t i = 1; i < size; ++i)
            if (operands[i] == 0.0) return 0.0;
        if (size == 0) return 0.0;
        double result = operands[0];
        for (size_t i = 1; i < size; ++i) result /= operands[i];
        return result;
    }
    std::string getExpressionString() const override {
        std::string expr = "[" + std::to_string(size) + "]\n" + formatOperand(operands[0]);
        for (size_t i = 1; i < size; ++i) {
            expr += " / " + formatOperand(operands[i]);
        }
        return expr;
    }
    void shuffle() override {
        if (size >= 2) std::swap(operands[0], operands[size - 1]);
    }
    void shuffle(size_t i, size_t j) override {
        if (i < size && j < size) std::swap(operands[i], operands[j]);
    }
};

// 5. CustomExpressionEvaluator (вариант 0: x1 * x2 + x3 + ...)
class CustomExpressionEvaluator : public ExpressionEvaluator, public IShuffle {
public:
    using ExpressionEvaluator::ExpressionEvaluator;
    double calculate() const override {
        if (size == 0) return 0.0;
        double result = (size >= 2) ? operands[0] * operands[1] : operands[0];
        for (size_t i = 2; i < size; ++i) result += operands[i];
        return result;
    }
    std::string getExpressionString() const override {
        std::string expr = "[" + std::to_string(size) + "]\n";
        if (size >= 1) expr += formatOperand(operands[0]);
        if (size >= 2) expr += " * " + formatOperand(operands[1]);
        for (size_t i = 2; i < size; ++i) {
            expr += " + " + formatOperand(operands[i]);
        }
        return expr;
    }
    void shuffle() override {
        if (size >= 2) std::swap(operands[0], operands[size - 1]);
    }
    void shuffle(size_t i, size_t j) override {
        if (i < size && j < size) std::swap(operands[i], operands[j]);
    }
};

//=============================================================================
// Задание 2. Классы по предметной области (вариант 1)
//=============================================================================

class ISalaryCalculation {
public:
    virtual double calculate() const = 0;
    virtual ~ISalaryCalculation() = default;
};

class Person {
protected:
    std::string fullName;
    std::string gender;
    int birthYear;
public:
    Person(const std::string& name, const std::string& g, int by)
        : fullName(name), gender(g), birthYear(by) {}
    virtual ~Person() = default;
    virtual void printInfo() const {
        std::cout << fullName << ", " << gender << ", " << birthYear;
    }
};

class Student : public Person, public ISalaryCalculation {
private:
    int enrollmentYear;
    std::string studentId;
    double averageGrade;
public:
    Student(const std::string& name, const std::string& g, int by,
        int enrollYear, const std::string& id, double avg)
        : Person(name, g, by), enrollmentYear(enrollYear), studentId(id), averageGrade(avg) {}
    double calculate() const override {
        return (averageGrade > 4.5) ? 1000.0 : 700.0;
    }
    void printInfo() const override {
        Person::printInfo();
        std::cout << ", Студент, зачетка: " << studentId
            << ", средний балл: " << averageGrade
            << ", стипендия: " << calculate() << std::endl;
    }
};

class Teacher : public Person, public ISalaryCalculation {
private:
    int startYear;
    std::string position;
    std::string degree;
    std::string title;
    int experience;
public:
    Teacher(const std::string& name, const std::string& g, int by,
        int start, const std::string& pos,
        const std::string& deg, const std::string& tit, int exp)
        : Person(name, g, by), startYear(start), position(pos), degree(deg), title(tit), experience(exp) {}
    double calculate() const override {
        double salary = 5000.0;
        if (degree == "кандидат") salary += 700;
        else if (degree == "доктор") salary += 1200;
        if (title == "доцент") salary += 2200;
        else if (title == "профессор") salary += 3500;
        salary += 700 * (experience / 5);
        return salary;
    }
    void printInfo() const override {
        Person::printInfo();
        std::cout << ", Преподаватель, стаж: " << experience << " лет, "
            << "зарплата: " << calculate() << std::endl;
    }
};

//=============================================================================
// Главная функция
//=============================================================================
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
#endif

    std::srand(static_cast<unsigned>(std::time(nullptr)));

    // -------------------- Задание 1 --------------------
    std::cout << "========== Задание 1. Арифметические выражения ==========\n";
    ExpressionEvaluator* evaluators[3];

    evaluators[0] = new CustomExpressionEvaluator(3);
    evaluators[0]->setOperand(0, 5);
    evaluators[0]->setOperand(1, 4);
    evaluators[0]->setOperand(2, -2);

    evaluators[1] = new Summator(10);
    double sum_operands[] = { 5, -2.5, 3.5, 8, 1.5, -9.5, 3, -4, 6.5, -2.5 };
    evaluators[1]->setOperands(sum_operands, 10);

    evaluators[2] = new Multiplier(3);
    double mult_operands[] = { 0.25, 8, 3.5 };
    evaluators[2]->setOperands(mult_operands, 3);

    std::cout << "\n--- Вывод выражений и результатов ---\n";
    for (size_t i = 0; i < 3; ++i) {
        evaluators[i]->logToScreen();
        evaluators[i]->logToFile("Lab3.log");
        std::cout << "Результат = " << evaluators[i]->calculate() << std::endl << std::endl;
    }

    std::cout << "--- Перемешивание операндов (IShuffle) ---\n";
    for (size_t i = 0; i < 3; ++i) {
        IShuffle* shuffler = dynamic_cast<IShuffle*>(evaluators[i]);
        if (shuffler) {
            std::cout << "Объект " << i << " поддерживает IShuffle.\n";
            std::cout << "До shuffle(): ";
            evaluators[i]->logToScreen();
            shuffler->shuffle();   // меняем первый и последний
            std::cout << "После shuffle(): ";
            evaluators[i]->logToScreen();
            std::cout << "Новый результат = " << evaluators[i]->calculate() << std::endl;
        }
        else {
            std::cout << "Объект " << i << " НЕ поддерживает IShuffle.\n";
        }
        std::cout << std::endl;
    }

    for (int i = 0; i < 3; ++i) delete evaluators[i];

    // -------------------- Задание 2 --------------------
    std::cout << "\n========== Задание 2. Студенты и преподаватели ==========\n";
    ISalaryCalculation* payees[4];
    payees[0] = new Student("Иванов Иван", "М", 2000, 2018, "123456", 4.8);
    payees[1] = new Student("Петрова Анна", "Ж", 2001, 2019, "234567", 4.2);
    payees[2] = new Teacher("Сидоров Петр", "М", 1980, 2005, "доцент", "кандидат", "доцент", 18);
    payees[3] = new Teacher("Кузнецова Ольга", "Ж", 1975, 1998, "профессор", "доктор", "профессор", 25);

    for (int i = 0; i < 4; ++i) {
        Person* person = dynamic_cast<Person*>(payees[i]);
        if (person) person->printInfo();
        else std::cout << "Сумма = " << payees[i]->calculate() << std::endl;
    }

    for (int i = 0; i < 4; ++i) delete payees[i];

    return 0;
}