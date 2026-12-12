
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(void)
{
  struct vmstat st;

  printf("Page table:\n");
  vmprint();

  if (vmstat(&st) < 0) {
    printf("vmstat failed\n");
    exit(1);
  }

  printf("\nBefore lazy allocation:\n");
  printf("sz=%ld resident=%ld lazy=%ld ptpages=%ld freepages=%ld\n",
         st.sz, st.resident, st.lazy, st.ptpages, st.freepages);

  // Request three lazy pages.
  char *p = sbrklazy(3 * 4096);

  if (p == (char *)-1) {
    printf("sbrklazy failed\n");
    exit(1);
  }

  if (vmstat(&st) < 0) {
    printf("vmstat failed\n");
    exit(1);
  }

  printf("\nAfter lazy allocation:\n");
  printf("sz=%ld resident=%ld lazy=%ld ptpages=%ld freepages=%ld\n",
         st.sz, st.resident, st.lazy, st.ptpages, st.freepages);

  // Access the first lazy page.
  p[0] = 42;

  if (vmstat(&st) < 0) {
    printf("vmstat failed\n");
    exit(1);
  }

  printf("\nAfter accessing one lazy page:\n");
  printf("sz=%ld resident=%ld lazy=%ld ptpages=%ld freepages=%ld\n",
         st.sz, st.resident, st.lazy, st.ptpages, st.freepages);

printf("\nTesting invalid vmstat pointer:\n");
printf("vmstat result = %d\n", vmstat((struct vmstat *)0));

  exit(0);
}

