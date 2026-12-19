/*
 * 项目名称：保研综合测评管理系统
 * 开发语言：C 语言
 * 功    能：管理员（辅导员）端负责学生信息的录入、修改、删除、查询、
 *           综合测评成绩计算、综合排序、保研资格评定与数据保存；
 *           学生端负责登录、查询个人测评信息、修改密码。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>

#define MAX_STU        200          /* 学生记录的最大条数 */
#define DATA_FILE      "student.txt"/* 数据文件名 */
#define QUALIFY_RATE   0.3          /* 保研资格比例：专业排名前 30% */
#define PASS_LINE      425          /* 英语六级合格线 */

/* ------------------------- 数据结构 ------------------------- */
typedef struct
{
    char  sno[12];        /* 学号 */
    char  name[20];       /* 姓名 */
    char  major[20];      /* 专业 */
    float gpa;            /* 平均绩点 */
    int   paperLevel;     /* 科研论文：0-无  1-普刊  2-核心 */
    int   paperNum;       /* 论文篇数 */
    int   compLevel;      /* 竞赛获奖：0-无 1-校级 2-省级 3-国家级 4-国家级特等 */
    int   cet6;           /* 英语六级成绩 */
    int   isCadre;        /* 是否学生干部：1-是 0-否 */
    char  psw[12];        /* 登录密码 */
    float total;          /* 综合排名分 */
    int   qualified;      /* 是否具有保研资格：1-是 0-否 */
} stuinfo;

/* 各级别对应的加分值 */
const char  *paperName[]  = {"无", "普刊", "核心"};
const char  *compName[]   = {"无", "校级", "省级", "国家级", "国家级特等"};
const float  paperScore[] = {0, 2, 5};
const float  compScore[]  = {0, 2, 4, 8, 12};

/* ------------------------- 全局变量 ------------------------- */
stuinfo stu[MAX_STU];      /* 存储全部学生记录的数组 */
int stuNum   = 0;          /* 当前记录条数 */
int savedFlag = 1;         /* 是否已保存：1-已保存 0-未保存 */

/* ------------------------- 公共小函数 ------------------------- */
/* 计算字符串在屏幕上的显示宽度：汉字占 2 列，ASCII 占 1 列 */
int strWidth(const char *s)
{
    int w = 0;
    while (*s)
    {
        if ((unsigned char)*s < 0x80)  w += 1;
        else if (((unsigned char)*s & 0xC0) != 0x80) w += 2;
        s++;
    }
    return w;
}

/* 输出字符串并按显示宽度补空格，保证中文表格列对齐 */
void printPad(const char *s, int width)
{
    int i, n = strWidth(s);
    printf("%s", s);
    for (i = n; i < width; i++) putchar(' ');
}

/* 读入一行字符串，去掉行尾的换行符 */
void readLine(char *buf, int size)
{
    size_t n;
    fflush(stdout);              /* 先输出提示信息，再等待输入，提示不会滞后显示 */
    if (fgets(buf, size, stdin) == NULL)
    {
        buf[0] = '\0';
        return;
    }
    n = strlen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = '\0';
}

/* 密码输入：用 * 代替输入的字符，回车（ASCII 13）结束 */
void getPass(char *pass)
{
    int i;
    fflush(stdout);
    for (i = 0; (pass[i] = getch()) != 13 && pass[i] != '\n' && pass[i] != EOF; i++)
        printf("*");
    pass[i] = '\0';
    printf("\n");
}

/* 暂停，按回车后继续 */
void pauseScreen(void)
{
    char tmp[8];
    printf("\n按回车键返回……");
    readLine(tmp, sizeof(tmp));
}

void clearScreen(void)
{
    fflush(stdout);       /* 先把缓冲区输出，再清屏，避免输出与清屏顺序错乱 */
    system("cls");
}

/* ------------------------- 测评计算 ------------------------- */
/* 计算一名学生的综合排名分：绩点*25 + 论文加分 + 竞赛加分 + 六级加分 + 干部加分 */
float calcTotal(stuinfo *p)
{
    float s = p->gpa * 25.0f;
    s += paperScore[p->paperLevel] * p->paperNum;       /* 科研论文加分 */
    s += compScore[p->compLevel];                       /* 竞赛获奖加分 */
    if (p->cet6 >= 550)      s += 6;                    /* 英语六级加分 */
    else if (p->cet6 >= 500) s += 4;
    else if (p->cet6 >= PASS_LINE) s += 2;
    if (p->isCadre) s += 1;                             /* 学生干部加分 */
    return s;
}

/* ------------------------- 显示 ------------------------- */
void showTitle(int withRank)
{
    if (withRank) printPad("排名", 6);
    printPad("学号", 12);
    printPad("姓名", 8);
    printPad("专业", 12);
    printPad("绩点", 7);
    printPad("科研论文", 12);
    printPad("竞赛获奖", 12);
    printPad("六级", 7);
    printPad("干部", 6);
    printPad("综合分", 9);
    printPad("保研资格", 7);
    printf("\n");
    printf("------------------------------------------------------------------------------------------\n");
}

void showOne(const stuinfo *p, int rank)
{
    char buf[40];
    if (rank > 0) { sprintf(buf, "%d", rank); printPad(buf, 6); }
    printPad(p->sno, 12);
    printPad(p->name, 8);
    printPad(p->major, 12);
    sprintf(buf, "%.2f", p->gpa);
    printPad(buf, 7);
    if (p->paperLevel == 0) strcpy(buf, "无");
    else sprintf(buf, "%s%d篇", paperName[p->paperLevel], p->paperNum);
    printPad(buf, 12);
    printPad(compName[p->compLevel], 12);
    if (p->cet6 > 0) sprintf(buf, "%d", p->cet6);
    else             strcpy(buf, "未考");
    printPad(buf, 7);
    printPad(p->isCadre ? "是" : "否", 6);
    sprintf(buf, "%.2f", p->total);
    printPad(buf, 9);
    printPad(p->qualified ? "有" : "无", 7);
    printf("\n");
}

void showAll(void)
{
    int i;
    if (stuNum == 0) { printf("暂无学生记录！\n"); return; }
    showTitle(0);
    for (i = 0; i < stuNum; i++) showOne(&stu[i], 0);
    printf("------------------------------------------------------------------------------------------\n");
    printf("共 %d 条记录。\n", stuNum);
}

/* ------------------------- 查找 ------------------------- */
int findBysno(const char *sno)
{
    int i;
    for (i = 0; i < stuNum; i++)
        if (strcmp(stu[i].sno, sno) == 0) return i;
    return -1;
}

/* ------------------------- 录入 ------------------------- */
void addStudent(void)
{
    stuinfo *p;
    char buf[64];
    if (stuNum >= MAX_STU) { printf("记录已满，无法继续录入！\n"); return; }
    p = &stu[stuNum];
    printf("请输入学号：");
    readLine(p->sno, sizeof(p->sno));
    if (strlen(p->sno) == 0) { printf("学号不能为空！\n"); return; }
    if (findBysno(p->sno) >= 0) { printf("学号 %s 已存在，录入失败！\n", p->sno); return; }
    printf("请输入姓名：");       readLine(p->name, sizeof(p->name));
    printf("请输入专业：");       readLine(p->major, sizeof(p->major));
    printf("请输入平均绩点：");   readLine(buf, sizeof(buf)); p->gpa = (float)atof(buf);
    printf("请输入科研论文级别（0-无 1-普刊 2-核心）：");
    readLine(buf, sizeof(buf)); p->paperLevel = atoi(buf);
    printf("请输入论文篇数：");   readLine(buf, sizeof(buf)); p->paperNum = atoi(buf);
    printf("请输入竞赛获奖级别（0-无 1-校级 2-省级 3-国家级 4-国家级特等）：");
    readLine(buf, sizeof(buf)); p->compLevel = atoi(buf);
    printf("请输入英语六级成绩（未参加填0）：");
    readLine(buf, sizeof(buf)); p->cet6 = atoi(buf);
    printf("是否担任学生干部（1-是 0-否）：");
    readLine(buf, sizeof(buf)); p->isCadre = atoi(buf);
    strcpy(p->psw, "123456");           /* 新生默认密码 */
    p->total = calcTotal(p);            /* 录入时即时算出综合排名分 */
    p->qualified = 0;
    stuNum++;
    savedFlag = 0;                      /* 有新记录，标记为未保存 */
    printf("\n录入成功！%s 的综合排名分为 %.2f 分。\n", p->name, p->total);
}

/* ------------------------- 修改 ------------------------- */
void modifyStudent(void)
{
    char sno[12], buf[64];
    int idx, choice;
    stuinfo *p;
    printf("请输入要修改的学号：");
    readLine(sno, sizeof(sno));
    idx = findBysno(sno);
    if (idx < 0) { printf("未找到学号为 %s 的学生！\n", sno); return; }
    p = &stu[idx];
    printf("\n当前记录：\n");
    showTitle(0); showOne(p, 0);
    printf("\n1-姓名 2-专业 3-绩点 4-论文 5-竞赛 6-六级 7-干部\n请选择要修改的项目：");
    readLine(buf, sizeof(buf));
    choice = atoi(buf);
    switch (choice)
    {
    case 1: printf("新的姓名："); readLine(p->name, sizeof(p->name));             break;
    case 2: printf("新的专业："); readLine(p->major, sizeof(p->major));           break;
    case 3: printf("新的绩点："); readLine(buf, sizeof(buf)); p->gpa = (float)atof(buf); break;
    case 4: printf("新的论文级别(0-2)："); readLine(buf, sizeof(buf)); p->paperLevel = atoi(buf);
            printf("新的论文篇数：");     readLine(buf, sizeof(buf)); p->paperNum = atoi(buf); break;
    case 5: printf("新的竞赛级别(0-4)："); readLine(buf, sizeof(buf)); p->compLevel = atoi(buf); break;
    case 6: printf("新的六级成绩："); readLine(buf, sizeof(buf)); p->cet6 = atoi(buf); break;
    case 7: printf("是否学生干部(1/0)："); readLine(buf, sizeof(buf)); p->isCadre = atoi(buf); break;
    default: printf("无效的选项！\n"); return;
    }
    p->total = calcTotal(p);     /* 修改后重新计算综合排名分 */
    savedFlag = 0;
    printf("\n修改成功！%s 的综合排名分更新为 %.2f 分。\n", p->name, p->total);
}

/* ------------------------- 删除 ------------------------- */
void deleteStudent(void)
{
    char sno[12], buf[8];
    int idx, i;
    printf("请输入要删除的学号：");
    readLine(sno, sizeof(sno));
    idx = findBysno(sno);
    if (idx < 0) { printf("未找到学号为 %s 的学生！\n", sno); return; }
    printf("确定删除 %s（%s）吗？（y/n）", stu[idx].name, stu[idx].sno);
    readLine(buf, sizeof(buf));
    if (buf[0] != 'y' && buf[0] != 'Y') { printf("已取消删除。\n"); return; }
    for (i = idx; i < stuNum - 1; i++) stu[i] = stu[i + 1];
    stuNum--;
    savedFlag = 0;
    printf("删除成功！当前共有 %d 条记录。\n", stuNum);
}

/* ------------------------- 查询 ------------------------- */
void searchStudent(void)
{
    char key[20], buf[8];
    int choice, i, found = 0;
    printf("1-按学号查询  2-按姓名查询  3-按专业查询\n请选择查询方式：");
    readLine(buf, sizeof(buf));
    choice = atoi(buf);
    printf("请输入查询关键字：");
    readLine(key, sizeof(key));
    showTitle(0);
    for (i = 0; i < stuNum; i++)
    {
        int hit = 0;
        if (choice == 1 && strcmp(stu[i].sno, key) == 0)  hit = 1;
        if (choice == 2 && strcmp(stu[i].name, key) == 0) hit = 1;
        if (choice == 3 && strcmp(stu[i].major, key) == 0) hit = 1;
        if (hit) { showOne(&stu[i], 0); found++; }
    }
    if (found == 0) printf("未查询到符合条件的记录！\n");
    else            printf("共查询到 %d 条记录。\n", found);
}

/* ------------------------- 计算、排序、评定 ------------------------- */
void calcAll(void)
{
    int i;
    for (i = 0; i < stuNum; i++) stu[i].total = calcTotal(&stu[i]);
    savedFlag = 0;
    printf("已重新计算 %d 名学生的综合排名分。\n", stuNum);
    showAll();
}

/* 按综合排名分降序做冒泡排序（只排序，不输出） */
void sortRecords(void)
{
    int i, j;
    stuinfo tmp;
    for (i = 0; i < stuNum - 1; i++)
        for (j = 0; j < stuNum - 1 - i; j++)
            if (stu[j].total < stu[j + 1].total)
            {
                tmp = stu[j]; stu[j] = stu[j + 1]; stu[j + 1] = tmp;
            }
}

void sortAll(void)
{
    sortRecords();
    savedFlag = 0;
    printf("已按综合排名分由高到低排序：\n\n");
    showAll();
}

/* 保研资格评定：排名前 30% 且六级达到 425 分 */
void judgeQualify(void)
{
    int i, num;
    if (stuNum == 0) { printf("暂无学生记录！\n"); return; }
    sortRecords();                              /* 先排序，学生的下标+1 即专业排名 */
    num = (int)(stuNum * QUALIFY_RATE + 0.999); /* 前 30%，向上取整 */
    for (i = 0; i < stuNum; i++)
        stu[i].qualified = (i < num && stu[i].cet6 >= PASS_LINE) ? 1 : 0;
    printf("\n=========== 保研资格评定结果（专业排名前 %d 名）===========\n\n", num);
    showTitle(1);                               /* 表头比普通列表多一列“排名” */
    for (i = 0; i < stuNum; i++)
        showOne(&stu[i], i + 1);                /* 输出专业排名与该生信息 */
    printf("\n");
    for (i = 0; i < stuNum; i++)
        if (stu[i].qualified)
            printf("* %s（%s）综合排名第 %d，综合排名分 %.2f，获得保研资格。\n",
                   stu[i].name, stu[i].major, i + 1, stu[i].total);
    printf("\n评定完成，共 %d 人获得保研资格。\n", num);
}

/* ------------------------- 文件读写 ------------------------- */
void saveData(void)
{
    FILE *fp;
    int i;
    fp = fopen(DATA_FILE, "w");
    if (fp == NULL) { printf("文件打开失败，保存失败！\n"); return; }
    fprintf(fp, "%d\n", stuNum);                /* 第一行写记录条数 */
    for (i = 0; i < stuNum; i++)
        fprintf(fp, "%s %s %s %.2f %d %d %d %d %d %s %.2f %d\n",
                stu[i].sno, stu[i].name, stu[i].major, stu[i].gpa,
                stu[i].paperLevel, stu[i].paperNum, stu[i].compLevel,
                stu[i].cet6, stu[i].isCadre, stu[i].psw,
                stu[i].total, stu[i].qualified);
    fclose(fp);
    savedFlag = 1;
    printf("数据已保存到文件 %s，共 %d 条记录。\n", DATA_FILE, stuNum);
}

void loadData(void)
{
    FILE *fp;
    int i;
    fp = fopen(DATA_FILE, "r");
    if (fp == NULL) { printf("未找到数据文件，本次以空表启动。\n"); return; }
    if (fscanf(fp, "%d", &stuNum) != 1) stuNum = 0;
    if (stuNum > MAX_STU) stuNum = MAX_STU;
    for (i = 0; i < stuNum; i++)
        fscanf(fp, "%s %s %s %f %d %d %d %d %d %s %f %d",
               stu[i].sno, stu[i].name, stu[i].major, &stu[i].gpa,
               &stu[i].paperLevel, &stu[i].paperNum, &stu[i].compLevel,
               &stu[i].cet6, &stu[i].isCadre, stu[i].psw,
               &stu[i].total, &stu[i].qualified);
    fclose(fp);
    savedFlag = 1;
    printf("已从文件 %s 读入 %d 条记录。\n", DATA_FILE, stuNum);
}

/* ------------------------- 登录 ------------------------- */
int teacherLogin(void)
{
    char name[] = "admin", pwd[] = "admin123";   /* 管理员账号与密码 */
    char username[20], userpwd[20];
    int count;
    clearScreen();
    printf("\n\n");
    printf("+--------------------------------------------+\n");
    printf("|            管理员（辅导员）登录             |\n");
    printf("+--------------------------------------------+\n");
    for (count = 1; count <= 3; count++)
    {
        printf("\n请输入用户名：");
        readLine(username, sizeof(username));
        printf("请输入密码：  ");
        getPass(userpwd);
        if (strcmp(name, username) == 0 && strcmp(pwd, userpwd) == 0)
            return 1;
        if (count < 3)
            printf("\n用户名或密码错误，还有 %d 次机会！\n", 3 - count);
    }
    printf("\n连续三次输入错误，系统退出。\n");
    return 0;
}

int studentLogin(int *pos)
{
    char sno[12], psw[20];
    int idx;
    clearScreen();
    printf("\n\n");
    printf("+--------------------------------------------+\n");
    printf("|               学 生 登 录                  |\n");
    printf("+--------------------------------------------+\n");
    printf("\n请输入学号：");
    readLine(sno, sizeof(sno));
    printf("请输入密码：");
    getPass(psw);
    idx = findBysno(sno);
    if (idx >= 0 && strcmp(stu[idx].psw, psw) == 0)
    {
        *pos = idx;
        return 1;
    }
    printf("\n学号或密码错误，登录失败！\n");
    return 0;
}

/* ------------------------- 学生端 ------------------------- */
void studentMenu(int pos)
{
    char buf[8];
    int choice;
    stuinfo *p = &stu[pos];
    while (1)
    {
        clearScreen();
        printf("\n\n== 学生端 ==  当前用户：%s  %s\n\n", p->sno, p->name);
        printf("  1. 查询个人测评信息\n");
        printf("  2. 修改登录密码\n");
        printf("  0. 退出登录\n");
        printf("\n请选择操作：");
        readLine(buf, sizeof(buf));
        choice = atoi(buf);
        switch (choice)
        {
        case 1:
            clearScreen();
            printf("\n个人测评信息如下：\n\n");
            showTitle(0);
            showOne(p, 0);
            printf("\n绩点成绩 %.2f，科研论文 %s%d篇，竞赛获奖 %s，"
                   "英语六级 %d 分，学生干部：%s\n",
                   p->gpa, paperName[p->paperLevel], p->paperNum,
                   compName[p->compLevel], p->cet6, p->isCadre ? "是" : "否");
            printf("综合排名分：%.2f 分\n", p->total);
            printf("保研资格：%s\n", p->qualified ? "有" : "暂无（需参加排名评定）");
            pauseScreen();
            break;
        case 2:
            printf("请输入新密码：");
            getPass(p->psw);
            savedFlag = 0;
            printf("密码修改成功，请牢记新密码！\n");
            pauseScreen();
            break;
        case 0:
            printf("已退出登录。\n");
            return;
        default:
            printf("无效的选项，请重新选择！\n");
            pauseScreen();
        }
    }
}

/* ------------------------- 管理员端 ------------------------- */
void teacherMenu(void)
{
    char buf[8];
    int choice;
    while (1)
    {
        clearScreen();
        printf("\n\n========== 保研综合测评管理系统（管理员端） ==========\n\n");
        printf("   1. 录入学生信息          6. 显示全部学生信息\n");
        printf("   2. 修改学生信息          7. 重新计算综合测评成绩\n");
        printf("   3. 删除学生信息          8. 按综合排名分排序\n");
        printf("   4. 查询学生信息          9. 保研资格评定\n");
        printf("   5. 保存数据文件          0. 退出系统\n\n");
        printf("======================================================\n");
        printf("请选择操作（0-9）：");
        readLine(buf, sizeof(buf));
        choice = atoi(buf);
        clearScreen();
        switch (choice)
        {
        case 1: addStudent();    break;
        case 2: modifyStudent(); break;
        case 3: deleteStudent(); break;
        case 4: searchStudent(); break;
        case 5: saveData();      break;
        case 6: showAll();       break;
        case 7: calcAll();       break;
        case 8: sortAll();       break;
        case 9: judgeQualify();  break;
        case 0:
            if (!savedFlag)
            {
                printf("数据尚未保存，是否保存后再退出？（y/n）");
                readLine(buf, sizeof(buf));
                if (buf[0] == 'y' || buf[0] == 'Y') saveData();
            }
            printf("感谢使用，再见！\n");
            return;
        default: printf("只能选择 0-9 之间的功能序号！\n");
        }
        pauseScreen();
    }
}

/* ------------------------- 主函数 ------------------------- */
int main(void)
{
    char buf[8];
    int role, pos = 0;
    loadData();
    while (1)
    {
        clearScreen();
        printf("\n\n");
        printf("+==========================================+\n");
        printf("|      保研综合测评管理系统  V1.0          |\n");
        printf("+==========================================+\n");
        printf("|           1. 管理员（辅导员）登录        |\n");
        printf("|           2. 学生登录                    |\n");
        printf("|           0. 退出系统                    |\n");
        printf("+==========================================+\n");
        printf("\n请选择登录身份：");
        readLine(buf, sizeof(buf));
        role = atoi(buf);
        if (role == 1)
        {
            if (teacherLogin()) teacherMenu();
        }
        else if (role == 2)
        {
            if (studentLogin(&pos)) studentMenu(pos);
        }
        else if (role == 0)
        {
            printf("感谢使用，再见！\n");
            break;
        }
        else
        {
            printf("只能选择 0、1 或 2，请重新选择！\n");
            pauseScreen();
        }
    }
    return 0;
}
