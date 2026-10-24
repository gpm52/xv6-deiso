#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"


int
main(int argc, char *argv[])
{
  int tickets;

  if(argc != 2) {
    fprintf(2, "Usage: settickets <number of tickets>\n");
    exit(1);
  }

  tickets = atoi(argv[1]);
  if (tickets < 1) {
    fprintf(2, "Error: number of tickets must be a possitive integer\n");
    exit(1);
  }

  if(settickets(tickets) < 0) {
    fprintf(2, "Error: failed to set tickets\n");
    exit(1);
  }

  exit(0);
}
