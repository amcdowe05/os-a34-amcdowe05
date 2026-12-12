
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

struct mutex lock;
int counter = 0;

void
worker(void *arg)
{
  int id = *(int *)arg;
  int self = thread_self();

  printf("Thread %d is running (thread_self = %d)\n", id, self);

  // Joining yourself should fail.
  int result = thread_join(self);
  printf("Thread %d self-join result = %d\n", id, result);

  // Test mutex locking.
  mutex_lock(&lock);
  counter++;
  thread_yield();
  mutex_unlock(&lock);

  printf("Thread %d is finished\n", id);
}

void
capacity_worker(void *arg)
{
  int id = *(int *)arg;

  printf("Capacity worker %d is running\n", id);
}

int
main(void)
{
  int a = 1;
  int b = 2;
  int c = 3;

  thread_init();

  printf("Main thread ID = %d\n", thread_self());

  int t1 = thread_create(worker, &a);
  int t2 = thread_create(worker, &b);

  printf("Created threads %d and %d\n", t1, t2);

  thread_yield();

  int j1 = thread_join(t1);
  int j2 = thread_join(t2);

  printf("Join results = %d and %d\n", j1, j2);
  printf("Counter = %d\n", counter);

  // Test invalid thread ID.
  printf("Invalid join result = %d\n", thread_join(99));

  // Test whether an exited thread slot can be reused.
  int t3 = thread_create(worker, &c);
  printf("Created replacement thread %d\n", t3);

  int j3 = thread_join(t3);
  printf("Replacement join result = %d\n", j3);

  // Test maximum number of threads.
  printf("\nTesting maximum thread capacity:\n");

  int ids[7];
  int tids[7];

  // Create the maximum of 7 additional threads.
  for (int i = 0; i < 7; i++) {
    ids[i] = i + 1;
    tids[i] = thread_create(capacity_worker, &ids[i]);

    printf("Created thread %d\n", tids[i]);
  }

  // An additional thread should fail.
  int extra = thread_create(capacity_worker, &ids[0]);
  printf("Extra thread creation result = %d\n", extra);

  // Let the workers run.
  thread_yield();

  // Join all seven workers.
  for (int i = 0; i < 7; i++) {
    printf("Join thread %d result = %d\n",
           tids[i], thread_join(tids[i]));
  }

  // Test yielding when no other threads are runnable.
  printf("\nTesting yield with no runnable threads:\n");
  thread_yield();
  printf("Yield returned successfully\n");

  printf("All tests finished\n");

  exit(0);
}

