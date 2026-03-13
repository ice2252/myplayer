#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "circle_bilinklist.h"

/*
	create_circle_bilinklist:创建双向循环链表的头节点
	返回值：
		Bilinklist *
*/
Bilinklist *create_circle_bilinklist(void)
{
	Bilinklist *head = (Bilinklist*)malloc(sizeof(Bilinklist));
	
	head->first = NULL;
    head->last = NULL;
	head->num = 0;
	
	return head;
}


/*
	tail_insert:使用尾插法创建双向循环链表
	@head:链表的头节点
	@data:待插入的数据
	返回值：
		void
*/
void tail_insert(Bilinklist *head, Elemtype data)
{
	if(head == NULL)  //代表链表不存在
	{
		return ;
	}

	//1.创建数据结点
	Binode *p = (Binode*)malloc(sizeof(Binode));
	p->data = (Elemtype)malloc(strlen(data)+1);
	strcpy(p->data, data);
	p->next = NULL;
	p->prev = NULL;

	//2.如果为空链表，直接插入
	if(head->first == NULL)
	{
		p->next = p;
		p->prev = p;
		head->first = head->last = p;
		head->num++;
		return ;
	}
	else//如果链表不为空，直接进行尾插
	{
		head->last->next = p;
		p->prev = head->last;
		head->last = p;
		head->first->prev = head->last;
		head->last->next = head->first;
	}
}

/*
	insert:往带头结点的双向循环链表中插入一个结点，依旧保持有序
	@head:链表头节点
	@data:待插入的数据
	返回值：
		void
*/
void insert(Bilinklist *head, Elemtype data)
{
	if(head == NULL)  //代表链表不存在
	{
		return ;
	}
	
	//1.创建数据结点
	Binode *p = (Binode*)malloc(sizeof(Binode));
	p->data = (Elemtype)malloc(strlen(data)+1);
	strcpy(p->data, data);
	p->next = NULL;
	p->prev = NULL;
	
	//2.如果为空链表，直接插入
	if(head->first == NULL)
	{
		p->next = p;
		p->prev = p;
		head->first = head->last = p;
		head->num++;
		return ;
	}
	
	//如果链表不为空，遍历找到插入位置
	Binode *pk = head->first;
	while(1)
	{
		if(pk->data > p->data) //找到了第一个比它要大的数据结点
		{
			break;
		}
		pk = pk->next;
		
		if(pk == head->first)//已经遍历完了一次，还没有找到
		{
			break;
		}
	}
	
	//分情况讨论插入
	//头插
	if(head->first == pk)
	{ 
		if(p->data < pk->data)  //头插
		{
			p->next = head->first;
			head->first->prev = p;
			p->prev = head->last;
			head->last->next = p;
			head->first = p;
		}
		else //尾插
		{
			head->last->next = p;
			p->prev = head->last;
			p->next = head->first;
			head->first->prev = p;
			head->last = p;
		}
	}
	else  //中间插
	{
		p->next = pk;
		p->prev = pk->prev;
		pk->prev->next = p;
		pk->prev = p;
	}
	
	head->num++;
}

/*
    print_circle_bilinklist:打印带头结点的双向循环链表
    @head:链表的头结点
    返回值：
        void
*/
void print_circle_bilinklist(Bilinklist *head)
{
    if(head == NULL)
    {
        return ;
    }

    Binode *p = head->first;
    while(p)
    {
        printf("%s\n", p->data);
        p = p->next;
        if(p == head->first)
        {
            break;
        }
    }
}

/*
	delete_circle_bilinklist_node_x:删除双向循环链表中所有数据域为x的结点
	@head:链表的头
	@x：待删除的数据
	返回值：
		void
*/
void delete_circle_bilinklist_node_x(Bilinklist *head, Elemtype x)
{
	if(head == NULL || head->first == NULL)
    {
    	return ;
    }
	//1.遍历找到要删除的那个结点
	Binode *px = head->first;
	Binode *ps = head->first;
	while(1)
	{
		int flag = 0;
		px = ps;
        while(px)
        {
            if(px->data == x) //找到了
            {
                flag = 1;
                break;
            }
            px = px->next;
            if(px == head->first) //没有找到
            {
                break;
            }
        }

        if(flag == 0)//如果循环结束，还没有找到
        {
            return ;
        }

		//极端情况考虑如果只有一个结点的情况
		if(px == px->next)
		{
			ps = NULL;
		}
		else
		{
			ps = px->next; //保存洗一次开始查找的位置
		}
		
        //2.分情况进行删除
		
        //头删
        if(px == head->first)
        {
            //极端情况考虑
            //只有一个结点，并且这个节点就是当前要被删除的结点
            if(px == px->next)
            {
                head->first = head->last = NULL;
            }
            else
            {
                head->first = px->next;
                head->last->next = head->first;
                head->first->prev = head->last;
            }
        }
        else if(px == head->last) //尾删
        {
            head->last = head->last->prev;
            head->last->next = head->first;
            head->first->prev = head->last;

        }
        else  //删中间
        {
            px->prev->next = px->next;
            px->next->prev = px->prev;
        }
        px->prev = NULL;
        px->next = NULL;
        free(px);
        head->num--;
	}
	
}

/*
	delete_circle_bilinklist:删除整个双向循环链表
	@head:链表的头
	返回值：
		void *
*/
void * delete_circle_bilinklist(Bilinklist *head)
{
	if(head == NULL)
	{
		return NULL;
	}

	//把链表的首尾断开，直接变成一条双向链表，再进行删除
	head->first->prev = NULL;
	head->last->next = NULL;

	Binode *p = head->first;
	while(p) //删除数据结点
	{
		head->first = head->first->next;
		p->next = NULL;
		if(head->first) //如果最后链表中只有一个数据结点的情况
		{
			head->first->prev = NULL;
		}
		free(p->data);
		p->data = NULL;
		free(p);
		p = head->first;
	}
	
	head->last = NULL;
	free(head); //删除头节点
	head = NULL;
	return head;
}