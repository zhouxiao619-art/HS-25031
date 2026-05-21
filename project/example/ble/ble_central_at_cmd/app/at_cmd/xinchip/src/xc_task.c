#include "xc_main.h"
#include "xc_head.h"

static task_handle_t *g_task_head = NULL;
static task_handle_t *g_task_run = NULL;

task_handle_t *xc_task_create(task_handle_t *task, task_func_t func)
{
	task_handle_t *tmp;

	if (task == NULL)
	{
		return NULL;
	}

	if (task)
	{
		task->func = func;
		task->run_flag = 1;
		if (g_task_head == NULL)
		{
			g_task_head = task;
			g_task_run = g_task_head;
		}
		else
		{
			tmp = g_task_head;
			while (tmp->next)
				tmp = tmp->next;
			tmp->next = task;
		}

		func();
		return task;
	}
	else
		return NULL;
}

void xc_task_delete(task_handle_t *task)
{
	if (task)
	{
		task->run_flag = 0;
	}
}

void xc_task_run(void)
{
	task_handle_t *tmp = g_task_run;

	if (tmp && tmp->func)
	{
		tmp->func();
		tmp = tmp->next;
		if (tmp)
			g_task_run = tmp;
		else
			g_task_run = g_task_head;
	}
}
