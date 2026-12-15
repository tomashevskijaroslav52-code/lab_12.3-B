#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
#include <cmath>
#include <stdexcept>
#include <windows.h>

using namespace std;

const int SURNAME_LEN = 41;      // розмір масиву для прізвища (40 символів + '\0')
const int SPECIALTY_COUNT = 5;   // кількість спеціальностей

// Спеціальності
enum Specialty
{
    COMPUTER_SCIENCE,       // Комп'ютерні науки
    INFORMATICS,            // Інформатика
    MATH_ECONOMICS,         // Математика та економіка
    PHYSICS_INFORMATICS,    // Фізика та інформатика
    LABOR_TRAINING          // Трудове навчання
};

// Запис про студента
struct Student
{
    char surname[SURNAME_LEN];  // прізвище
    int course;                 // курс
    Specialty specialty;        // спеціальність
    int physics;                // оцінка з фізики
    int math;                   // оцінка з математики
    union                       // третя оцінка (залежить від спеціальності)
    {
        int programming;        // з програмування (Комп'ютерні науки)
        int numericalMethods;   // з чисельних методів (Інформатика)
        int pedagogy;           // з педагогіки (всі інші спеціальності)
    };
};

// ---------------------------------------------------------------------------
// Допоміжні функції: рядки та кодування
// ---------------------------------------------------------------------------

// Перетворює рядок з кодування Windows-1251 в UTF-16
wstring AnsiToWide(const string& s)
{
    if (s.empty())
        return L"";
    int len = MultiByteToWideChar(1251, 0, s.c_str(), -1, nullptr, 0);
    wstring w(len, L'\0');
    MultiByteToWideChar(1251, 0, s.c_str(), -1, &w[0], len);
    w.resize(len - 1);
    return w;
}

// Перетворює рядок з кодування Windows-1251 в UTF-8 (для виведення на екран)
string AnsiToUtf8(const string& s)
{
    if (s.empty())
        return "";
    wstring w = AnsiToWide(s);
    int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    string u(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &u[0], len, nullptr, nullptr);
    u.resize(len - 1);
    return u;
}

// Повертає номер літери в українському алфавіті (для порівняння прізвищ)
int LetterRank(wchar_t c)
{
    if (c >= 0x0410 && c <= 0x042F)                          // А–Я  ->  а–я
        c += 0x20;
    else if (c == 0x0404 || c == 0x0406 || c == 0x0407)      // Є, І, Ї  ->  є, і, ї
        c += 0x50;
    else if (c == 0x0490)                                    // Ґ  ->  ґ
        c = 0x0491;
    else if (c >= L'A' && c <= L'Z')                         // латиниця
        c += 0x20;

    const wchar_t* alphabet =
        L"\u0430\u0431\u0432\u0433\u0491\u0434\u0435\u0454\u0436\u0437\u0438\u0456\u0457"
        L"\u0439\u043a\u043b\u043c\u043d\u043e\u043f\u0440\u0441\u0442\u0443\u0444\u0445"
        L"\u0446\u0447\u0448\u0449\u044c\u044e\u044f";

    for (int i = 0; alphabet[i] != L'\0'; i++)
        if (alphabet[i] == c)
            return i;
    return 1000 + c;    // інші символи – після літер алфавіту
}

// Порівнює два прізвища в алфавітному порядку: < 0, якщо a < b; 0, якщо рівні; > 0, якщо a > b
int CompareSurnames(const string& a, const string& b)
{
    wstring wa = AnsiToWide(a);
    wstring wb = AnsiToWide(b);
    size_t n = wa.size() < wb.size() ? wa.size() : wb.size();

    for (size_t i = 0; i < n; i++)
    {
        int diff = LetterRank(wa[i]) - LetterRank(wb[i]);
        if (diff != 0)
            return diff;
    }
    return (int)wa.size() - (int)wb.size();
}

// ---------------------------------------------------------------------------
// Допоміжні функції: дані про студента
// ---------------------------------------------------------------------------

// Повертає назву спеціальності
string GetSpecialtyName(Specialty specialty)
{
    switch (specialty)
    {
    case COMPUTER_SCIENCE:      return "Комп'ютерні науки";
    case INFORMATICS:           return "Інформатика";
    case MATH_ECONOMICS:        return "Математика та економіка";
    case PHYSICS_INFORMATICS:   return "Фізика та інформатика";
    default:                    return "Трудове навчання";
    }
}

// Повертає третю оцінку студента (з програмування / чисельних методів / педагогіки)
int GetThirdGrade(const Student& s)
{
    switch (s.specialty)
    {
    case COMPUTER_SCIENCE:  return s.programming;
    case INFORMATICS:       return s.numericalMethods;
    default:                return s.pedagogy;
    }
}

// Повертає суму трьох оцінок студента
int GetGradesSum(const Student& s)
{
    return s.physics + s.math + GetThirdGrade(s);
}

// Повертає середній бал студента
double GetAverage(const Student& s)
{
    return GetGradesSum(s) / 3.0;
}

// Порівнює двох студентів: в першу чергу – за середнім балом, в другу – за оцінкою
// з математики, в останню – за прізвищем (всі критерії – за зростанням)
int CompareStudents(const Student& a, const Student& b)
{
    int diff = GetGradesSum(a) - GetGradesSum(b);   // порівняння сум еквівалентне порівнянню середніх балів
    if (diff != 0)
        return diff;

    diff = a.math - b.math;
    if (diff != 0)
        return diff;

    return CompareSurnames(a.surname, b.surname);
}

// Порівнює студента із шуканими значеннями (середній бал, оцінка з математики, прізвище)
int CompareWithKey(const Student& s, double average, int math, const string& surname)
{
    double studentAverage = GetAverage(s);
    if (fabs(studentAverage - average) >= 0.005)    // середні бали вважаємо рівними з точністю до сотих
        return studentAverage < average ? -1 : 1;

    if (s.math != math)
        return s.math < math ? -1 : 1;

    int diff = CompareSurnames(s.surname, surname);
    return diff < 0 ? -1 : (diff > 0 ? 1 : 0);
}

// ---------------------------------------------------------------------------
// Введення даних з контролем помилок
// ---------------------------------------------------------------------------

// Вводить ціле число з діапазону [minValue; maxValue]
int InputInt(const string& prompt, int minValue, int maxValue)
{
    int value;
    while (true)
    {
        cout << prompt;
        if (cin >> value && value >= minValue && value <= maxValue)
        {
            cin.ignore(10000, '\n');
            return value;
        }
        if (cin.eof())
            throw runtime_error("Введення перервано");
        cout << "Помилка! Введіть ціле число від " << minValue << " до " << maxValue << "." << endl;
        cin.clear();
        cin.ignore(10000, '\n');
    }
}

// Вводить дійсне число з діапазону [minValue; maxValue]
double InputDouble(const string& prompt, double minValue, double maxValue)
{
    double value;
    while (true)
    {
        cout << prompt;
        if (cin >> value && value >= minValue && value <= maxValue)
        {
            cin.ignore(10000, '\n');
            return value;
        }
        if (cin.eof())
            throw runtime_error("Введення перервано");
        cout << "Помилка! Введіть число від " << minValue << " до " << maxValue << "." << endl;
        cin.clear();
        cin.ignore(10000, '\n');
    }
}

// Вводить прізвище (непорожнє, до 40 символів, без цифр)
string InputSurname()
{
    string surname;
    while (true)
    {
        cout << "  Прізвище: ";
        getline(cin, surname);
        if (cin.eof())
            throw runtime_error("Введення перервано");

        bool correct = !surname.empty() && surname.size() < SURNAME_LEN;
        for (size_t i = 0; i < surname.size() && correct; i++)
            if (surname[i] >= '0' && surname[i] <= '9')
                correct = false;

        if (correct)
            return surname;
        cout << "Помилка! Прізвище має бути непорожнім, не довшим за 40 символів і без цифр." << endl;
    }
}

// Вводить спеціальність
Specialty InputSpecialty()
{
    cout << "  Спеціальність:" << endl;
    for (int i = 0; i < SPECIALTY_COUNT; i++)
        cout << "    " << i + 1 << " - " << GetSpecialtyName((Specialty)i) << endl;
    return (Specialty)(InputInt("  Ваш вибір: ", 1, SPECIALTY_COUNT) - 1);
}

// Вводить дані про одного студента
Student InputStudent()
{
    Student s = {};
    string surname = InputSurname();
    surname.copy(s.surname, SURNAME_LEN - 1);
    s.surname[surname.size()] = '\0';

    s.course = InputInt("  Курс (1-6): ", 1, 6);
    s.specialty = InputSpecialty();
    s.physics = InputInt("  Оцінка з фізики (1-5): ", 1, 5);
    s.math = InputInt("  Оцінка з математики (1-5): ", 1, 5);

    switch (s.specialty)
    {
    case COMPUTER_SCIENCE:
        s.programming = InputInt("  Оцінка з програмування (1-5): ", 1, 5);
        break;
    case INFORMATICS:
        s.numericalMethods = InputInt("  Оцінка з чисельних методів (1-5): ", 1, 5);
        break;
    default:
        s.pedagogy = InputInt("  Оцінка з педагогіки (1-5): ", 1, 5);
        break;
    }
    return s;
}

// ---------------------------------------------------------------------------
// Доступ до записів файлів
// ---------------------------------------------------------------------------

// Повертає кількість записів у файлі структур
int CountRecords(istream& f)
{
    f.clear();
    f.seekg(0, ios::end);
    return (int)(f.tellg() / sizeof(Student));
}

// Читає з файлу запис з номером pos (нумерація з 0)
void ReadStudent(istream& f, int pos, Student& s)
{
    f.clear();
    f.seekg((streamoff)pos * sizeof(Student), ios::beg);
    f.read((char*)&s, sizeof(Student));
    if (!f)
        throw runtime_error("Помилка читання з файлу");
}

// Записує у файл запис з номером pos (нумерація з 0)
void WriteStudent(ostream& f, int pos, const Student& s)
{
    f.clear();
    f.seekp((streamoff)pos * sizeof(Student), ios::beg);
    f.write((const char*)&s, sizeof(Student));
    if (!f)
        throw runtime_error("Помилка запису у файл");
}

// Читає з індексного файлу число з номером pos
int ReadIndex(istream& f, int pos)
{
    int value;
    f.clear();
    f.seekg((streamoff)pos * sizeof(int), ios::beg);
    f.read((char*)&value, sizeof(int));
    if (!f)
        throw runtime_error("Помилка читання індексного файлу");
    return value;
}

// Записує в індексний файл число value на позицію pos
void WriteIndex(ostream& f, int pos, int value)
{
    f.clear();
    f.seekp((streamoff)pos * sizeof(int), ios::beg);
    f.write((const char*)&value, sizeof(int));
    if (!f)
        throw runtime_error("Помилка запису в індексний файл");
}

// ---------------------------------------------------------------------------
// Виведення таблиці
// ---------------------------------------------------------------------------

// Виводить текст у клітинку заданої ширини (ширина рахується в символах, а не в байтах UTF-8)
void PrintCell(const string& text, int width)
{
    int length = 0;
    for (size_t i = 0; i < text.size(); i++)
        if ((text[i] & 0xC0) != 0x80)
            length++;

    cout << "| " << text;
    for (int i = length; i < width; i++)
        cout << ' ';
    cout << ' ';
}

// Виводить шапку таблиці
void PrintTableHeader()
{
    cout << string(113, '=') << endl;
    PrintCell("№", 3);
    PrintCell("Прізвище", 14);
    PrintCell("Курс", 4);
    PrintCell("Спеціальність", 23);
    PrintCell("Фізика", 6);
    PrintCell("Математика", 10);
    PrintCell("Програм.", 8);
    PrintCell("Чис. мет.", 9);
    PrintCell("Педагог.", 8);
    cout << "|" << endl;
    cout << string(113, '=') << endl;
}

// Виводить один рядок таблиці
void PrintStudentRow(int number, const Student& s)
{
    PrintCell(to_string(number), 3);
    PrintCell(AnsiToUtf8(s.surname), 14);
    PrintCell(to_string(s.course), 4);
    PrintCell(GetSpecialtyName(s.specialty), 23);
    PrintCell(to_string(s.physics), 6);
    PrintCell(to_string(s.math), 10);
    PrintCell(s.specialty == COMPUTER_SCIENCE ? to_string(s.programming) : "", 8);
    PrintCell(s.specialty == INFORMATICS ? to_string(s.numericalMethods) : "", 9);
    PrintCell(s.specialty != COMPUTER_SCIENCE && s.specialty != INFORMATICS ? to_string(s.pedagogy) : "", 8);
    cout << "|" << endl;
    cout << string(113, '-') << endl;
}

// ---------------------------------------------------------------------------
// Дії над файлами
// ---------------------------------------------------------------------------

// Створює файл і заповнює його введеними з клавіатури даними
void CreateFile(const string& fileName)
{
    ofstream f(fileName, ios::binary);
    if (!f)
        throw runtime_error("Не вдалося створити файл");

    int pos = 0;
    int again;
    do
    {
        cout << "Студент № " << pos + 1 << ":" << endl;
        Student s = InputStudent();
        WriteStudent(f, pos, s);
        pos++;
        again = InputInt("Додати ще одного студента? (1 - так, 0 - ні): ", 0, 1);
    } while (again == 1);
}

// Виводить вміст файлу у вигляді таблиці
void PrintFile(const string& fileName)
{
    ifstream f(fileName, ios::binary);
    if (!f)
        throw runtime_error("Не вдалося відкрити файл");

    int n = CountRecords(f);
    cout << endl << "Студенти групи (фізичний порядок записів)" << endl;
    PrintTableHeader();
    for (int i = 0; i < n; i++)
    {
        Student s;
        ReadStudent(f, i, s);
        PrintStudentRow(i + 1, s);
    }
}

// Виводить вміст файлу у вигляді таблиці в порядку, заданому індексним файлом
void PrintFileByIndex(const string& fileName, const string& indexName)
{
    ifstream f(fileName, ios::binary);
    ifstream idx(indexName, ios::binary);
    if (!f)
        throw runtime_error("Не вдалося відкрити файл");
    if (!idx)
        throw runtime_error("Не вдалося відкрити індексний файл (спочатку побудуйте його)");

    int n = CountRecords(f);
    cout << endl << "Студенти групи (індексне впорядкування)" << endl;
    PrintTableHeader();
    for (int i = 0; i < n; i++)
    {
        Student s;
        ReadStudent(f, ReadIndex(idx, i), s);
        PrintStudentRow(i + 1, s);
    }
}

// Фізично впорядковує файл (метод бульбашки): середній бал, оцінка з математики, прізвище
void SortFilePhysically(const string& fileName)
{
    fstream f(fileName, ios::in | ios::out | ios::binary);
    if (!f)
        throw runtime_error("Не вдалося відкрити файл");

    int n = CountRecords(f);
    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - i - 1; j++)
        {
            Student a, b;
            ReadStudent(f, j, a);
            ReadStudent(f, j + 1, b);
            if (CompareStudents(a, b) > 0)      // міняємо місцями записи у файлі
            {
                WriteStudent(f, j, b);
                WriteStudent(f, j + 1, a);
            }
        }
}

// Будує індексний файл: номери записів у порядку зростання (середній бал, математика, прізвище)
void BuildIndexFile(const string& fileName, const string& indexName)
{
    ifstream f(fileName, ios::binary);
    if (!f)
        throw runtime_error("Не вдалося відкрити файл");
    fstream idx(indexName, ios::in | ios::out | ios::binary | ios::trunc);
    if (!idx)
        throw runtime_error("Не вдалося створити індексний файл");

    int n = CountRecords(f);
    for (int i = 0; i < n; i++)         // початкові індекси: 0, 1, 2, ...
        WriteIndex(idx, i, i);

    for (int i = 0; i < n - 1; i++)     // впорядковуємо індексний файл
        for (int j = 0; j < n - i - 1; j++)
        {
            int ia = ReadIndex(idx, j);
            int ib = ReadIndex(idx, j + 1);
            Student a, b;
            ReadStudent(f, ia, a);
            ReadStudent(f, ib, b);
            if (CompareStudents(a, b) > 0)
            {
                WriteIndex(idx, j, ib);
                WriteIndex(idx, j + 1, ia);
            }
        }
}

// Бінарний пошук у фізично впорядкованому файлі.
// Повертає номер запису (з 0) або -1, якщо студента не знайдено
int BinarySearchPhysical(const string& fileName, double average, int math, const string& surname)
{
    ifstream f(fileName, ios::binary);
    if (!f)
        throw runtime_error("Не вдалося відкрити файл");

    int low = 0;
    int high = CountRecords(f) - 1;
    while (low <= high)
    {
        int mid = (low + high) / 2;
        Student s;
        ReadStudent(f, mid, s);

        int cmp = CompareWithKey(s, average, math, surname);
        if (cmp == 0)
            return mid;
        if (cmp < 0)
            low = mid + 1;
        else
            high = mid - 1;
    }
    return -1;
}

// Бінарний пошук у файлі за індексним файлом.
// Повертає номер запису у файлі даних (з 0) або -1, якщо студента не знайдено
int BinarySearchIndexed(const string& fileName, const string& indexName,
    double average, int math, const string& surname)
{
    ifstream f(fileName, ios::binary);
    ifstream idx(indexName, ios::binary);
    if (!f)
        throw runtime_error("Не вдалося відкрити файл");
    if (!idx)
        throw runtime_error("Не вдалося відкрити індексний файл (спочатку побудуйте його)");

    idx.seekg(0, ios::end);
    int low = 0;
    int high = (int)(idx.tellg() / sizeof(int)) - 1;     // кількість індексів = розмір файлу / sizeof(int)

    while (low <= high)
    {
        int mid = (low + high) / 2;
        int record = ReadIndex(idx, mid);
        Student s;
        ReadStudent(f, record, s);

        int cmp = CompareWithKey(s, average, math, surname);
        if (cmp == 0)
            return record;
        if (cmp < 0)
            low = mid + 1;
        else
            high = mid - 1;
    }
    return -1;
}

// ---------------------------------------------------------------------------
// Меню та головна програма
// ---------------------------------------------------------------------------

// Виводить меню
void PrintMenu()
{
    cout << endl << "================ МЕНЮ ================" << endl;
    cout << "1 - Створити файл" << endl;
    cout << "2 - Вивести файл на екран" << endl;
    cout << "3 - Фізично впорядкувати файл" << endl;
    cout << "4 - Побудувати індексний файл" << endl;
    cout << "5 - Вивести файл за індексним впорядкуванням" << endl;
    cout << "6 - Бінарний пошук студента (файл має бути фізично впорядкований)" << endl;
    cout << "7 - Бінарний пошук студента (за індексним файлом)" << endl;
    cout << "0 - Вихід" << endl;
}

// Вводить ключ пошуку та виводить результат пошуку; indexName порожнє – пошук у фізично впорядкованому файлі
void FindStudent(const string& fileName, const string& indexName)
{
    string surname = InputSurname();
    double average = InputDouble("  Середній бал (1-5): ", 1, 5);
    int math = InputInt("  Оцінка з математики (1-5): ", 1, 5);

    int pos;
    if (indexName.empty())
        pos = BinarySearchPhysical(fileName, average, math, surname);
    else
        pos = BinarySearchIndexed(fileName, indexName, average, math, surname);

    if (pos == -1)
    {
        cout << "Такий студент не навчається." << endl;
        return;
    }

    ifstream f(fileName, ios::binary);
    Student s;
    ReadStudent(f, pos, s);
    cout << "Студент навчається. Його запис у файлі:" << endl;
    PrintTableHeader();
    PrintStudentRow(pos + 1, s);
}

int main()
{
    SetConsoleCP(1251);             // введення (прізвища) – у кодуванні 1251
    SetConsoleOutputCP(CP_UTF8);    // виведення – в UTF-8

    string fileName;
    try
    {
        do
        {
            cout << "Введіть ім'я бінарного файлу: ";
            getline(cin, fileName);
        } while (fileName.empty() && cin);

        string indexName = fileName + ".idx";
        int choice;
        do
        {
            PrintMenu();
            choice = InputInt("Ваш вибір: ", 0, 7);
            try
            {
                switch (choice)
                {
                case 1: CreateFile(fileName); break;
                case 2: PrintFile(fileName); break;
                case 3: SortFilePhysically(fileName); cout << "Файл впорядковано." << endl; break;
                case 4: BuildIndexFile(fileName, indexName); cout << "Індексний файл побудовано." << endl; break;
                case 5: PrintFileByIndex(fileName, indexName); break;
                case 6: FindStudent(fileName, ""); break;
                case 7: FindStudent(fileName, indexName); break;
                }
            }
            catch (const runtime_error& ex)
            {
                cout << "Помилка: " << ex.what() << endl;
            }
        } while (choice != 0);
    }
    catch (const exception& ex)
    {
        cout << "Помилка: " << ex.what() << endl;
        return 1;
    }
    return 0;
}
