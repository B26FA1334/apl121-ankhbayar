/*
 * APL121 Бие даалт №2: Оюутны дүнгийн систем
 * Оюутан бүрийн хичээлийн оноо, кредитийг хадгалж голч (GPA) бодно,
 * ID болон нэрээр хайна, голчоор эрэмбэлнэ, дүнгийн хуудас хэвлэнэ.
 * Өгөгдлийг data/students.txt файлд хадгална.
 *
 * Компайл:  gcc -Wall -Wextra -o gpa main.c
 * Ажиллуулах: ./gpa   (Windows: gpa.exe)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_STUDENTS 100
#define MAX_COURSES  10
#define NAME_LEN     50
#define COURSE_LEN   40
#define DATA_FILE    "data/students.txt"

/* Нэг хичээлийн дүн */
typedef struct {
    char name[COURSE_LEN];
    int score;      /* 0-100 оноо */
    int credit;     /* кредит, 1-6 */
} Course;

/* Нэг оюутан: хичээлүүдийн массивтай */
typedef struct {
    int id;
    char name[NAME_LEN];
    int courseCount;
    Course courses[MAX_COURSES];
} Student;

/* ---------- Функцийн прототипүүд ---------- */
void   readLine(char *buf, int size);
void   printCol(const char *text, int width);
int    readInt(const char *prompt, int min, int max);
void   readText(const char *prompt, char *buf, int size);
void   showMenu(void);
void   handleChoice(int choice, Student *list, int *count);
int    loadFromFile(Student *list, int *count);
int    saveToFile(const Student *list, int count);
void   addStudent(Student *list, int *count);
void   addCourse(Student *s);
void   listStudents(const Student *list, int count);
int    findById(const Student *list, int count, int id);
void   searchById(const Student *list, int count);
void   searchByName(const Student *list, int count);
void   sortByGpa(Student *list, int count);
void   printTranscript(const Student *s);
void   deleteStudent(Student *list, int *count);
double scoreToPoint(int score);
const char *scoreToLetter(int score);
double sumPoints(const Course *c, int n);
int    sumCredits(const Course *c, int n);
double calcGpa(const Student *s);

/* ---------- main ---------- */
int main(void)
{
    Student list[MAX_STUDENTS];
    int count = 0;
    int choice;

#ifdef _WIN32
    SetConsoleOutputCP(65001);   /* Монгол үсэг зөв харуулах */
    SetConsoleCP(65001);
#endif

    if (loadFromFile(list, &count))
        printf("Файлаас %d оюутны мэдээлэл ачааллаа.\n", count);
    else
        printf("Өгөгдлийн файл олдсонгүй, хоосон жагсаалтаар эхэллээ.\n");

    do {
        showMenu();
        choice = readInt("Сонголт: ", 0, 9);
        handleChoice(choice, list, &count);
    } while (choice != 0);

    if (saveToFile(list, count))
        printf("Өгөгдөл хадгалагдлаа. Баяртай!\n");
    else
        printf("Анхаар: файлд хадгалж чадсангүй (%s).\n", DATA_FILE);
    return 0;
}

/* ---------- Оролт шалгах туслах функцүүд ---------- */

/* Нэг мөр уншиж, төгсгөлийн '\n'-ийг арилгана */
void readLine(char *buf, int size)
{
    if (fgets(buf, size, stdin) == NULL) {   /* EOF: программ гацахгүй */
        buf[0] = '\0';
        return;
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n')
        buf[len - 1] = '\0';
    else {                                   /* хэт урт мөрийн үлдэгдлийг цэвэрлэнэ */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
}

/* min..max хоорондох бүхэл тоо авах хүртэл дахин асууна.
   Үсэг, хоосон мөр, хязгаараас гадуур тоо оруулбал программ унахгүй. */
int readInt(const char *prompt, int min, int max)
{
    char buf[64];
    char *end;
    long value;

    while (1) {
        printf("%s", prompt);
        if (feof(stdin)) return min;         /* оролт дууссан бол хамгийн бага утга */
        readLine(buf, sizeof(buf));
        value = strtol(buf, &end, 10);
        if (end == buf || *end != '\0')
            printf("  Алдаа: зөвхөн тоо оруулна уу.\n");
        else if (value < min || value > max)
            printf("  Алдаа: %d-%d хооронд тоо оруулна уу.\n", min, max);
        else
            return (int)value;
    }
}

/* Хоосон биш, '|' тэмдэгтгүй текст авна ('|' нь файлын тусгаарлагч) */
void readText(const char *prompt, char *buf, int size)
{
    while (1) {
        printf("%s", prompt);
        if (feof(stdin)) { strcpy(buf, "?"); return; }
        readLine(buf, size);
        if (strlen(buf) == 0)
            printf("  Алдаа: хоосон байж болохгүй.\n");
        else if (strchr(buf, '|') != NULL)
            printf("  Алдаа: '|' тэмдэгт хэрэглэж болохгүй.\n");
        else
            return;
    }
}

/* Кирилл үсэг UTF-8-д 2 байт эзэлдэг тул printf("%-20s") багана зөрүүлдэг.
   Энэ функц үсгийн тоогоор (strlen-ээр байт тоолж, үргэлжлэл байтыг хасаж) зай нөхнө. */
void printCol(const char *text, int width)
{
    int letters = 0;
    size_t len = strlen(text);
    for (size_t i = 0; i < len; i++)
        if (((unsigned char)text[i] & 0xC0) != 0x80)   /* шинэ тэмдэгтийн эхлэл */
            letters++;
    printf("%s", text);
    for (int i = letters; i < width; i++)
        putchar(' ');
}

/* ---------- Цэс ---------- */

void showMenu(void)
{
    printf("\n====== ОЮУТНЫ ДҮНГИЙН СИСТЕМ ======\n");
    printf(" 1. Оюутан нэмэх\n");
    printf(" 2. Бүх оюутныг харах\n");
    printf(" 3. ID-аар хайх\n");
    printf(" 4. Нэрээр хайх\n");
    printf(" 5. Оюутанд хичээлийн дүн нэмэх\n");
    printf(" 6. Голчоор эрэмбэлэх\n");
    printf(" 7. Дүнгийн хуудас хэвлэх\n");
    printf(" 8. Оюутан устгах\n");
    printf(" 9. Одоо хадгалах\n");
    printf(" 0. Гарах (хадгална)\n");
}

void handleChoice(int choice, Student *list, int *count)
{
    int id, idx;

    switch (choice) {
    case 1: addStudent(list, count); break;
    case 2: listStudents(list, *count); break;
    case 3: searchById(list, *count); break;
    case 4: searchByName(list, *count); break;
    case 5:
        id = readInt("Оюутны ID: ", 1, 999999);
        idx = findById(list, *count, id);
        if (idx < 0) printf("  %d ID-тай оюутан олдсонгүй.\n", id);
        else addCourse(&list[idx]);              /* заагчаар дамжуулж өөрчилнө */
        break;
    case 6:
        sortByGpa(list, *count);
        printf("Голчоор буурахаар эрэмбэллээ.\n");
        listStudents(list, *count);
        break;
    case 7:
        id = readInt("Оюутны ID: ", 1, 999999);
        idx = findById(list, *count, id);
        if (idx < 0) printf("  %d ID-тай оюутан олдсонгүй.\n", id);
        else printTranscript(&list[idx]);
        break;
    case 8: deleteStudent(list, count); break;
    case 9:
        if (saveToFile(list, *count)) printf("Хадгаллаа.\n");
        else printf("Хадгалж чадсангүй.\n");
        break;
    case 0: break;
    default: printf("Буруу сонголт.\n");
    }
}

/* ---------- Файл ---------- */

/* Формат:  id|нэр|хичээлийн_тоо
            хичээл|оноо|кредит   (хичээл бүрт нэг мөр) */
int loadFromFile(Student *list, int *count)
{
    FILE *fp = fopen(DATA_FILE, "r");
    if (fp == NULL) return 0;

    *count = 0;
    Student s;
    while (*count < MAX_STUDENTS &&
           fscanf(fp, " %d|%49[^|]|%d", &s.id, s.name, &s.courseCount) == 3) {
        if (s.courseCount < 0 || s.courseCount > MAX_COURSES) break; /* эвдэрсэн файл */
        int ok = 1;
        for (int i = 0; i < s.courseCount; i++) {
            Course *c = &s.courses[i];
            if (fscanf(fp, " %39[^|]|%d|%d", c->name, &c->score, &c->credit) != 3) {
                ok = 0;
                break;
            }
        }
        if (!ok) break;
        list[(*count)++] = s;
    }
    fclose(fp);
    return 1;
}

int saveToFile(const Student *list, int count)
{
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp == NULL) return 0;

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d|%s|%d\n", list[i].id, list[i].name, list[i].courseCount);
        for (int j = 0; j < list[i].courseCount; j++)
            fprintf(fp, "%s|%d|%d\n", list[i].courses[j].name,
                    list[i].courses[j].score, list[i].courses[j].credit);
    }
    fclose(fp);
    return 1;
}

/* ---------- Оюутан нэмэх, устгах ---------- */

/* list массив болон count-ийг заагчаар авч өөрчилнө */
void addStudent(Student *list, int *count)
{
    if (*count >= MAX_STUDENTS) {
        printf("  Жагсаалт дүүрсэн байна.\n");
        return;
    }
    Student *s = &list[*count];
    int id = readInt("Оюутны ID (1-999999): ", 1, 999999);
    if (findById(list, *count, id) >= 0) {
        printf("  %d ID аль хэдийн бүртгэлтэй.\n", id);
        return;
    }
    s->id = id;
    readText("Нэр: ", s->name, NAME_LEN);
    s->courseCount = 0;

    int n = readInt("Хэдэн хичээлийн дүн оруулах вэ (0-10): ", 0, MAX_COURSES);
    for (int i = 0; i < n; i++)
        addCourse(s);

    (*count)++;
    printf("  %s нэмэгдлээ. Голч: %.2f\n", s->name, calcGpa(s));
}

/* Нэг оюутны struct-ийг заагчаар авч хичээл нэмнэ */
void addCourse(Student *s)
{
    if (s->courseCount >= MAX_COURSES) {
        printf("  Хичээлийн тоо дээд хэмжээндээ хүрсэн.\n");
        return;
    }
    Course *c = &s->courses[s->courseCount];
    readText("  Хичээлийн нэр: ", c->name, COURSE_LEN);
    c->score  = readInt("  Оноо (0-100): ", 0, 100);
    c->credit = readInt("  Кредит (1-6): ", 1, 6);
    s->courseCount++;
}

void deleteStudent(Student *list, int *count)
{
    int id = readInt("Устгах оюутны ID: ", 1, 999999);
    int idx = findById(list, *count, id);
    if (idx < 0) {
        printf("  %d ID-тай оюутан олдсонгүй.\n", id);
        return;
    }
    printf("  %s устгагдлаа.\n", list[idx].name);
    for (int i = idx; i < *count - 1; i++)   /* ард талынхыг нэг нэгээр урагшлуулна */
        list[i] = list[i + 1];
    (*count)--;
}

/* ---------- Харуулах, хайх ---------- */

void listStudents(const Student *list, int count)
{
    if (count == 0) {
        printf("  Бүртгэлтэй оюутан алга.\n");
        return;
    }
    printf("\n%-8s ", "ID");
    printCol("Нэр", 25);
    printf(" Кредит   Голч\n");
    printf("------------------------------------------------\n");
    for (int i = 0; i < count; i++) {
        printf("%-8d ", list[i].id);
        printCol(list[i].name, 25);
        printf(" %6d %6.2f\n", sumCredits(list[i].courses, list[i].courseCount),
               calcGpa(&list[i]));
    }
}

/* Шугаман хайлт: олдвол индекс, үгүй бол -1 */
int findById(const Student *list, int count, int id)
{
    for (int i = 0; i < count; i++)
        if (list[i].id == id)
            return i;
    return -1;
}

void searchById(const Student *list, int count)
{
    int id = readInt("Хайх ID: ", 1, 999999);
    int idx = findById(list, count, id);
    if (idx < 0)
        printf("  %d ID-тай оюутан олдсонгүй.\n", id);
    else
        printf("  Олдлоо: %d  %s  голч %.2f\n", list[idx].id, list[idx].name,
               calcGpa(&list[idx]));
}

/* Нэрээр хайна: бүтэн нэр (strcmp) эсвэл нэрийн хэсэг (strstr) */
void searchByName(const Student *list, int count)
{
    char key[NAME_LEN];
    int found = 0;
    readText("Хайх нэр (бүтэн эсвэл хэсэг): ", key, NAME_LEN);

    for (int i = 0; i < count; i++) {
        if (strcmp(list[i].name, key) == 0 || strstr(list[i].name, key) != NULL) {
            printf("  %d  %s  голч %.2f\n", list[i].id, list[i].name, calcGpa(&list[i]));
            found++;
        }
    }
    if (found == 0)
        printf("  \"%s\" нэртэй оюутан олдсонгүй.\n", key);
}

/* ---------- Эрэмбэлэлт ---------- */

/* Bubble sort: голч ихээс бага руу. Массивыг заагчаар авч байрыг нь солино. */
void sortByGpa(Student *list, int count)
{
    for (int i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (int j = 0; j < count - 1 - i; j++) {
            if (calcGpa(&list[j]) < calcGpa(&list[j + 1])) {
                Student tmp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = tmp;
                swapped = 1;
            }
        }
        if (!swapped) break;   /* аль хэдийн эрэмбэлэгдсэн */
    }
}

/* ---------- Голч бодох ---------- */

/* Монгол улсын их дээд сургуулийн 4.0 шкал */
double scoreToPoint(int score)
{
    if (score >= 96) return 4.0;
    if (score >= 91) return 3.7;
    if (score >= 88) return 3.3;
    if (score >= 84) return 3.0;
    if (score >= 81) return 2.7;
    if (score >= 78) return 2.3;
    if (score >= 74) return 2.0;
    if (score >= 71) return 1.7;
    if (score >= 68) return 1.3;
    if (score >= 64) return 1.0;
    if (score >= 60) return 0.7;
    return 0.0;
}

const char *scoreToLetter(int score)
{
    if (score >= 96) return "A";
    if (score >= 91) return "A-";
    if (score >= 88) return "B+";
    if (score >= 84) return "B";
    if (score >= 81) return "B-";
    if (score >= 78) return "C+";
    if (score >= 74) return "C";
    if (score >= 71) return "C-";
    if (score >= 68) return "D+";
    if (score >= 64) return "D";
    if (score >= 60) return "D-";
    return "F";
}

/* РЕКУРСИВ: n хичээлийн (үнэлгээний оноо x кредит)-ийн нийлбэр.
   Суурь тохиолдол: хичээл үлдээгүй бол 0.
   Алхам: эхний хичээлийн оноо + үлдсэн n-1 хичээлийн нийлбэр. */
double sumPoints(const Course *c, int n)
{
    if (n <= 0)
        return 0.0;
    return scoreToPoint(c[0].score) * c[0].credit + sumPoints(c + 1, n - 1);
}

/* РЕКУРСИВ: нийт кредит */
int sumCredits(const Course *c, int n)
{
    if (n <= 0)
        return 0;
    return c[0].credit + sumCredits(c + 1, n - 1);
}

/* Голч = Σ(оноо x кредит) / Σкредит */
double calcGpa(const Student *s)
{
    int credits = sumCredits(s->courses, s->courseCount);
    if (credits == 0)
        return 0.0;                 /* 0-д хуваахаас сэргийлнэ */
    return sumPoints(s->courses, s->courseCount) / credits;
}

void printTranscript(const Student *s)
{
    printf("\n========== ДҮНГИЙН ХУУДАС ==========\n");
    printf("ID: %d\nНэр: %s\n", s->id, s->name);
    printf("------------------------------------\n");
    printCol("Хичээл", 20);
    printf("  Оноо Кредит Үсэг\n");
    for (int i = 0; i < s->courseCount; i++) {
        printCol(s->courses[i].name, 20);
        printf(" %5d %6d %4s\n", s->courses[i].score, s->courses[i].credit,
               scoreToLetter(s->courses[i].score));
    }
    printf("------------------------------------\n");
    printf("Нийт кредит: %d   Голч (GPA): %.2f\n",
           sumCredits(s->courses, s->courseCount), calcGpa(s));
}
