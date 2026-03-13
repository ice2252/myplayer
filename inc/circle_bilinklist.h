#ifndef __CIRCLE_BILINKLIST_H__
#define __CIRCLE_BILINKLIST_H__

//数据元素类型
typedef char* Elemtype;

//数据结点
typedef struct binode
{
	Elemtype data;//数据域
	
	struct binode *next;  //保存下一个结点的地址
	struct binode *prev;  //保存上一个结点的地址
}Binode;
 
//头节点
typedef struct bilinklist
{
	Binode *first;//指向链表的第一个结点
    Binode *last;//指向链表的最后一个结点
	int num; //数据结点的个数
}Bilinklist;

//函数声明
/*
	create_circle_bilinklist:创建双向循环链表的头节点
	返回值：
		Bilinklist *
*/
Bilinklist *create_circle_bilinklist(void);

/*
	insert:往带头结点的双向循环链表中插入一个结点，依旧保持有序
	@head:链表头节点
	@data:待插入的数据
	返回值：
		void
*/
void insert(Bilinklist *head, Elemtype data);

/*
    print_circle_bilinklist:打印带头结点的双向循环链表
    @head:链表的头结点
    返回值：
        void
*/
void print_circle_bilinklist(Bilinklist *head);

/*
	delete_circle_bilinklist_node_x:删除双向循环链表中所有数据域为x的结点
	@head:链表的头
	@x：待删除的数据
	返回值：
		void
*/
void delete_circle_bilinklist_node_x(Bilinklist *head, Elemtype x);

/*
	delete_circle_bilinklist:删除整个双向循环链表
	@head:链表的头
	返回值：
		void *
*/
void * delete_circle_bilinklist(Bilinklist *head);

/*
	tail_insert:使用尾插法创建双向循环链表
	@head:链表的头节点
	@data:待插入的数据
	返回值：
		void
*/
void tail_insert(Bilinklist *head, Elemtype data);

#endif