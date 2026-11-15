#include "kernel/types.h"
#include "user/user.h"

int main(void) {
  for (int i = 0; i < 3; i++) {
    if (fork() == 0) {
      for (int k = 0; k < 5; k++) {
        for (volatile int j = 0; j < 20000000; j++);
        printf("proceso %d vuelta %d\n", i, k);
      }
      exit(0);
    }
  }
  for (int i = 0; i < 3; i++) wait(0);
  exit(0);
}
