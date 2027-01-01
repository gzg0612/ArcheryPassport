#include "platform/desktop/simulator.h"
#include <cstring>
#include <unistd.h>

int main(int argc, char **argv) {
  return runSimulator(argc == 2 && std::strcmp(argv[1], "--smoke") == 0,
                      getpid());
}
