
#include "kernel/types.h"
#include "user/user.h"

#define THREAD_MAX 8
#define THREAD_STACK_SIZE 8192

enum thread_state {
  THREAD_FREE,
  THREAD_RUNNABLE,
  THREAD_RUNNING,
  THREAD_EXITED
};

struct context {
  uint64 ra;
  uint64 sp;

  uint64 s0;
  uint64 s1;
  uint64 s2;
  uint64 s3;
  uint64 s4;
  uint64 s5;
  uint64 s6;
  uint64 s7;
  uint64 s8;
  uint64 s9;
  uint64 s10;
  uint64 s11;
};

struct thread {
  enum thread_state state;
  struct context context;

  void (*fn)(void *);
  void *arg;
};

static struct thread threads[THREAD_MAX];

static char stacks[THREAD_MAX][THREAD_STACK_SIZE]
    __attribute__((aligned(16)));

static int current_tid = 0;
static int initialized = 0;

extern void thread_switch(struct context *, struct context *);

static void thread_start(void);

void
thread_init(void)
{
  if (initialized)
    return;

  for (int i = 0; i < THREAD_MAX; i++)
    threads[i].state = THREAD_FREE;

  threads[0].state = THREAD_RUNNING;

  current_tid = 0;
  initialized = 1;
}

int thread_create(void (*fn)(void *), void *arg) {
  int tid;

  if (!initialized)
    thread_init();


  for (tid = 1; tid < THREAD_MAX; tid++) {

    if (threads[tid].state == THREAD_FREE)
      break;
  }

  if (tid == THREAD_MAX) {
    return -1;
  }

  threads[tid].fn = fn;
  threads[tid].arg = arg;
  threads[tid].state = THREAD_RUNNABLE;

  uint64 top = (uint64)&stacks[tid][THREAD_STACK_SIZE];
  top &= ~((uint64)15);

  threads[tid].context.sp = top;
  threads[tid].context.ra = (uint64)thread_start;

  return tid;
}

void
thread_yield(void)
{
  int next;

  if (!initialized)
    return;

  for (int step = 1; step < THREAD_MAX; step++) {

    next = (current_tid + step) % THREAD_MAX;

    if (threads[next].state == THREAD_RUNNABLE) {

      int old = current_tid;

      threads[old].state = THREAD_RUNNABLE;
      threads[next].state = THREAD_RUNNING;

      current_tid = next;

      thread_switch(
          &threads[old].context,
          &threads[next].context);

      return;
    }
  }
}

void
thread_exit(void)
{
  int old = current_tid;
  int next;

  if (!initialized || old == 0)
    exit(0);

  threads[old].state = THREAD_EXITED;

  for (int step = 1; step < THREAD_MAX; step++) {

    next = (old + step) % THREAD_MAX;

    if (threads[next].state == THREAD_RUNNABLE) {

      threads[next].state = THREAD_RUNNING;

      current_tid = next;

      thread_switch(
          &threads[old].context,
          &threads[next].context);

      break;
    }
  }

  for (;;)
    ;
}

int
thread_join(int tid)
{
  if (!initialized ||
      tid <= 0 ||
      tid >= THREAD_MAX ||
      tid == current_tid ||
      threads[tid].state == THREAD_FREE)
    return -1;

  while (threads[tid].state != THREAD_EXITED)
    thread_yield();

  threads[tid].state = THREAD_FREE;

  threads[tid].fn = 0;
  threads[tid].arg = 0;

  return 0;
}

int
thread_self(void)
{
  return current_tid;
}

static void
thread_start(void)
{
  void (*fn)(void *) = threads[current_tid].fn;

  void *arg = threads[current_tid].arg;

  fn(arg);

  thread_exit();
}

void
mutex_lock(struct mutex *m)
{
  while (__sync_lock_test_and_set(&m->locked, 1) != 0)
    thread_yield();
}

void
mutex_unlock(struct mutex *m)
{
  __sync_lock_release(&m->locked);
}

