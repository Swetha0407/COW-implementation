#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(void)
{
  char *memory;
  int pid;

  memory = sbrk(4096);

  if (memory == (char *)-1) {
    printf("COWTEST: memory allocation failed\n");
    exit(1);
  }

  memory[0] = 'A';

  printf("COWTEST: Parent initial value = %c\n", memory[0]);

  pid = fork();

  if (pid < 0) {
    printf("COWTEST: fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    printf("COWTEST: Child initial value = %c\n", memory[0]);

    memory[0] = 'B';

    printf("COWTEST: Child modified value = %c\n", memory[0]);

    exit(0);
  }

  wait(0);

  printf("COWTEST: Parent value after child write = %c\n", memory[0]);

  if (memory[0] != 'A') {
    printf("COWTEST: FAILED\n");
    exit(1);
  }

  printf("COWTEST: PASSED - Parent memory remains unchanged\n");

  exit(0);
}
