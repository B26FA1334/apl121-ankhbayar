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

    do {
        showMenu();
        choice = readInt("Сонголт: ", 0, 9);
        handleChoice(choice, list, &count);
    } while (choice != 0);

    printf("Баяртай!\n");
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
    (void)list; (void)count;

    switch (choice) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        printf("Энэ хэсэг хийгдэж байна.\n");
        break;
    case 0: break;
    default: printf("Буруу сонголт.\n");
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
