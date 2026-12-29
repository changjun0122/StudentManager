#include "student_manager.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 申请一个节点并做基本初始化：data 由调用方填充，next 置空 */
static Node* CreateNode(void)
{
	Node* node = (Node*)malloc(sizeof(Node));
	if (!node)
	{
		printf("malloc failed\n");
		return NULL;
	}
	node->next = NULL;
	return node;
}

/* 打印主菜单，返回用户输入的序号 */
int menu(void)
{
	printf("**********************************\n");
	printf("*\t欢迎使用学生管理系统\t *\n");
	printf("**********************************\n");
	printf("*          请选择功能            *\n");
	printf("**********************************\n");
	printf("*        1.录入学生信息\t\t *\n");
	printf("*        2.打印学生信息\t\t *\n");
	printf("*        3.保存学生信息\t\t *\n");
	printf("*        4.读取学生信息\t\t *\n");
	printf("*        5.统计学生信息\t\t *\n");
	printf("*        6.查找学生信息\t\t *\n");
	printf("*        7.修改学生信息\t\t *\n");
	printf("*        8.删除学生信息\t\t *\n");
	printf("*        0.退出系统\t\t *\n");
	printf("**********************************\n");
	printf("select>");

	int select = -1;
	if (scanf("%d", &select) != 1)
	{
		if (feof(stdin))
		{
			/* 输入流已结束（如管道输入读完），直接当作退出，避免死循环 */
			return Quit;
		}
		/* 输入了非数字时清掉缓冲区，防止菜单被反复刷屏 */
		int c;
		while ((c = getchar()) != '\n' && c != EOF)
		{
		}
		return -1;
	}
	return select;
}

/*
 * 录入一名学生：头插法插入链表。
 * 头插法不需要遍历，O(1) 完成插入；代价是打印顺序与录入顺序相反。
 */
bool entryStudent(List* list)
{
	Node* node = CreateNode();
	if (!node)
	{
		return false;
	}

	printf("输入学生学号：");
	if (scanf("%llu", &node->stu.number) != 1) goto invalid;

	printf("输入学生姓名：");
	if (scanf("%31s", node->stu.name) != 1) goto invalid;

	printf("输入学生语文成绩：");
	if (scanf("%f", &node->stu.chinese) != 1) goto invalid;

	printf("输入学生数学成绩：");
	if (scanf("%f", &node->stu.math) != 1) goto invalid;

	printf("输入学生英语成绩：");
	if (scanf("%f", &node->stu.english) != 1) goto invalid;

	node->next = list->front;
	list->front = node;
	list->size++;
	return true;

invalid:
	free(node);
	printf("学生信息不完整，未录入\n");
	return false;
}

/* 遍历链表打印全部学生 */
void printStudent(List* list)
{
	printf("**********************************\n");
	printf("*\t欢迎使用学生管理系统\t *\n");
	printf("**********************************\n");
	printf("*学号 * 姓名 * 语文 * 数学 * 英语*\n");
	printf("**********************************\n");

	if (list->front == NULL)
	{
		printf("*            暂无学生            *\n");
		printf("**********************************\n");
		return;
	}

	Node* curNode = list->front;
	while (curNode != NULL)
	{
		printf("*%-4llu * %-4s * %-4.1f * %-4.1f * %-4.1f*\n",
			curNode->stu.number, curNode->stu.name,
			curNode->stu.chinese, curNode->stu.math, curNode->stu.english);
		curNode = curNode->next;
	}
}

/* 二进制存档：整块结构体直接写盘，体积小、读写快，但用记事本打不开 */
bool saveStudent(List* list)
{
	FILE* fp = fopen("students.data", "wb");
	if (!fp)
	{
		perror("students.data");
		return false;
	}

	Node* curNode = list->front;
	while (curNode != NULL)
	{
		if (fwrite(&curNode->stu, sizeof(Student), 1, fp) != 1)
		{
			break;
		}
		curNode = curNode->next;
	}

	if (fclose(fp) != 0 || curNode != NULL)
	{
		fprintf(stderr, "students.data 保存失败\n");
		return false;
	}
	return true;
}

/* 文本存档：一行一名学生，字段用空白分隔，可以用记事本直接改 */
bool saveStudentHuman(List* list)
{
	FILE* fp = fopen("student.txt", "w");
	if (!fp)
	{
		perror("student.txt");
		return false;
	}

	Node* curNode = list->front;
	while (curNode != NULL)
	{
		if (fprintf(fp, "%-4llu %-4s %-4.1f %-4.1f %-4.1f\n",
			curNode->stu.number, curNode->stu.name,
			curNode->stu.chinese, curNode->stu.math, curNode->stu.english) < 0)
		{
			break;
		}
		curNode = curNode->next;
	}

	if (fclose(fp) != 0 || curNode != NULL)
	{
		fprintf(stderr, "student.txt 保存失败\n");
		return false;
	}
	return true;
}

/* 从二进制存档读取，读到末尾或读失败就停 */
void readStudent(List* list)
{
	FILE* fp = fopen("students.data", "rb");
	if (!fp)
	{
		perror("file open failed");
		return;
	}

	Node* node = CreateNode();
	while (node != NULL && fread(&node->stu, sizeof(Student), 1, fp) == 1)
	{
		node->next = list->front;
		list->front = node;
		list->size++;
		node = CreateNode();
	}
	free(node);

	fclose(fp);
}

void clearStudents(List* list)
{
	while (list->front)
	{
		Node* node = list->front;
		list->front = node->next;
		free(node);
	}
	list->size = 0;
}

/* 先按文件顺序构建临时链表，读取中断时保留原数据。 */
bool readStudentHuman(List* list, bool startup)
{
	FILE* fp = fopen("student.txt", "r");
	if (!fp)
	{
		if (!startup || errno != ENOENT)
		{
			perror("student.txt");
			return false;
		}
		/* 只剩二进制存档时不能把它当作首次运行的空目录。 */
		FILE* backup = fopen("students.data", "rb");
		if (!backup && errno == ENOENT)
		{
			return true;
		}
		if (backup) fclose(backup);
		fprintf(stderr, "请先恢复 student.txt，已保留 students.data\n");
		return false;
	}

	List loaded = { 0 };
	Node** tail = &loaded.front;
	char line[256];
	while (fgets(line, sizeof(line), fp))
	{
		Student stu = { 0 };
		char extra;
		int fields = sscanf(line, "%llu %31s %f %f %f %c",
			&stu.number, stu.name, &stu.chinese, &stu.math, &stu.english, &extra);
		if (fields == EOF) continue;
		if (fields != 5 || (!strchr(line, '\n') && !feof(fp)))
		{
			fprintf(stderr, "student.txt 记录格式错误，已取消读取\n");
			goto failed;
		}
		Node* node = CreateNode();
		if (!node)
		{
			goto failed;
		}
		node->stu = stu;
		*tail = node;
		tail = &node->next;
		loaded.size++;
	}
	if (ferror(fp))
	{
		perror("student.txt");
		goto failed;
	}
	fclose(fp);
	clearStudents(list);
	*list = loaded;
	return true;

failed:
	fclose(fp);
	clearStudents(&loaded);
	return false;
}

/* 统计人数：演示链表遍历，同时也和 list->size 相互印证 */
void statisticsStudentCount(List* list)
{
	int count = 0;
	Node* curNode = list->front;
	while (curNode != NULL)
	{
		count++;
		curNode = curNode->next;
	}
	printf("学生总人数为：%d\n", count);
}

/*
 * 按学号或姓名查找。
 * 先把输入当成数字解析一次：解析成功说明用户想按学号查，
 * 解析失败（如输入的是姓名）number 会保持一个不可能出现的哨兵值。
 */
Node* findStudent(List* list)
{
	char buffer[32];
	printf("请输入要查找的学生学号或姓名>");
	scanf("%31s", buffer);

	unsigned long long number = (unsigned long long)-1;
	sscanf(buffer, "%llu", &number);

	Node* curNode = list->front;
	while (curNode != NULL)
	{
		if (strcmp(curNode->stu.name, buffer) == 0 ||
			curNode->stu.number == number)
		{
			return curNode;
		}
		curNode = curNode->next;
	}
	return NULL;
}

/* 修改：找到学生后只允许改三科成绩 */
bool alterStudent(List* list)
{
	char buffer[32];
	printf("请输入要修改的学生学号或姓名>");
	if (scanf("%31s", buffer) != 1) return false;

	unsigned long long number = (unsigned long long)-1;
	sscanf(buffer, "%llu", &number);

	Node* curNode = list->front;
	while (curNode != NULL)
	{
		if (strcmp(curNode->stu.name, buffer) == 0 ||
			curNode->stu.number == number)
		{
			printf("请输入要修改的学生的 语文成绩 数学成绩 英语成绩>");
			Student updated = curNode->stu;
			if (scanf("%f %f %f", &updated.chinese, &updated.math, &updated.english) != 3)
			{
				printf("成绩不完整，未修改\n");
				return false;
			}
			curNode->stu = updated;
			printf("修改成功\n");
			return true;
		}
		curNode = curNode->next;
	}

	printf("没有找到该学生，修改失败\n");
	return false;
}

/* 删除：需要记住前驱节点，因为它要接管被删节点的 next */
bool removeStudent(List* list)
{
	if (list->size == 0)
	{
		printf("暂无学生\n");
		return false;
	}

	char buffer[32];
	printf("请输入要删除的学生学号或姓名>");
	if (scanf("%31s", buffer) != 1) return false;

	unsigned long long number = (unsigned long long)-1;
	sscanf(buffer, "%llu", &number);

	Node* curNode = list->front;
	Node* prevNode = NULL;
	while (curNode != NULL)
	{
		if (strcmp(curNode->stu.name, buffer) == 0 ||
			curNode->stu.number == number)
		{
			break;
		}

		prevNode = curNode;
		curNode = curNode->next;
	}

	if (curNode)
	{
		if (prevNode == NULL)
		{
			/* 删除的是首节点 */
			list->front = curNode->next;
		}
		else
		{
			prevNode->next = curNode->next;
		}
		free(curNode);
		list->size--;
		printf("删除成功\n");
		return true;
	}
	printf("没有找到该学生，删除失败\n");
	return false;
}
