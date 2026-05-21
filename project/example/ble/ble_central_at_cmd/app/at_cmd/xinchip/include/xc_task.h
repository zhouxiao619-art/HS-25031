#ifndef _XC_TASK_H_
#define _XC_TASK_H_

#ifdef __cplusplus
extern "C"
{
#endif

  /**
   * @brief Task handle.
   */
  typedef void (*task_func_t)(void);

  /**
   * @brief Task data structure.
   */
  typedef struct
  {
    void *next;
    task_func_t func;
    uint8_t run_flag;
  } task_handle_t;

  /**
   * @brief Create a task.
   *
   * @param task - a variable pointing to the task handle.
   * @param func - a pointer to the application-defined function to be executed by the task.
   *
   * @return the task handle.
   */
  task_handle_t *xc_task_create(task_handle_t *task, task_func_t func);

  /**
   * @brief Stop task.
   *
   * @param task - the task handle.
   */
  void xc_task_delete(task_handle_t *task);

#ifdef __cplusplus
}
#endif

#endif /* _XC_TASK_H_ */
