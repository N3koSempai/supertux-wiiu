// The Wii U cannot start other programs: opening links and folders just fails.
#include <errno.h>
#include <spawn.h>
#include <sys/wait.h>

int posix_spawnp(pid_t* pid, const char* file, const posix_spawn_file_actions_t* actions,
                 const posix_spawnattr_t* attributes, char* const argv[], char* const envp[])
{
  return ENOSYS;
}

pid_t waitpid(pid_t pid, int* status, int options)
{
  errno = ECHILD;
  return -1;
}
