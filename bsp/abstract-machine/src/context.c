#include <am.h>
#include <klib.h>
#include <rtthread.h>

typedef struct {
  void (*tentry)(void *);
  void *parameter;
  void (*texit)(void);
} ThreadArgs;

static void wrapper(ThreadArgs *args) {
  args->tentry(args->parameter);
  args->texit();
  while (1);
}

static Context* ev_handler(Event e, Context *c) {
  switch (e.event) {
    case EVENT_YIELD: {
      rt_thread_t current = rt_thread_self();
      rt_ubase_t *param = (rt_ubase_t *)current->user_data;
      rt_ubase_t to = param[0];
      rt_ubase_t from = param[1];

      if (from != 0)
        *(Context **)from = c;
      c = *(Context **)to;
      break;
    }

    case EVENT_IRQ_TIMER:
    case EVENT_IRQ_IODEV:
      break;

    default: printf("Unhandled event ID = %d\n", e.event); assert(0);
  }
  return c;
}

void __am_cte_init() {
  cte_init(ev_handler);
}

void rt_hw_context_switch_to(rt_ubase_t to) {
  rt_thread_t current = rt_thread_self();
  rt_ubase_t data = current->user_data;
  rt_ubase_t param[2] = {to, 0};

  current->user_data = (rt_ubase_t)param;
  yield();
  current->user_data = data;
}

void rt_hw_context_switch(rt_ubase_t from, rt_ubase_t to) {
  rt_thread_t current = rt_thread_self();
  rt_ubase_t data = current->user_data;
  rt_ubase_t param[2] = {to, from};

  current->user_data = (rt_ubase_t)param;
  yield();
  current->user_data = data;
}

void rt_hw_context_switch_interrupt(void *context, rt_ubase_t from, rt_ubase_t to, struct rt_thread *to_thread) {
  assert(0);
}

rt_uint8_t *rt_hw_stack_init(void *tentry, void *parameter, rt_uint8_t *stack_addr, void *texit) {
  uintptr_t stack_bottom = (uintptr_t)stack_addr;
  stack_bottom = (stack_bottom + 7) & ~0x7UL;

  stack_bottom -= sizeof(ThreadArgs);
  ThreadArgs *args = (ThreadArgs *)stack_bottom;
  args->tentry = tentry;
  args->parameter = parameter;
  args->texit = texit;

  Area kstack = {
    .end = (void *)stack_bottom
  };
  Context *ctx = kcontext(kstack, (void *)wrapper, args);
  return (rt_uint8_t *)ctx;
}
