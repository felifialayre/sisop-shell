#include "defs.h"
#include "types.h"
#include "readline.h"
#include "runcmd.h"
#include "signal.h"


char prompt[PRMTLEN] = { 0 };

// runs a shell command
static void
run_shell()
{
	char *cmd;

	while ((cmd = read_line(prompt)) != NULL)
		if (run_cmd(cmd) == EXIT_SHELL)
			return;
}

// initializes the shell
// with the "HOME" directory
static void
init_shell()
{
	char buf[BUFLEN] = { 0 };
	char *home = getenv("HOME");

	if (chdir(home) < 0) {
		snprintf(buf, sizeof buf, "cannot cd to %s ", home);
		perror(buf);
	} else {
		snprintf(prompt, sizeof prompt, "(%s)", home);
	}
}

void
handler(int sig)
{
	int saved_errno = errno;
	char buf[64];
	pid_t pid;
	int id_padre = getpid();
	pid = waitpid(0, &status, WNOHANG);

	if (pid > 0) {
		int len =
		        snprintf(buf, sizeof(buf), "==> terminado: PID=%d\n$", pid);
		write(WRITE, buf, len);
	}

	errno = saved_errno;
}

void
inicializar_handler()
{
	stack_t ss;
	ss.ss_sp = malloc(SIGSTKSZ);
	if (ss.ss_sp == NULL) {
		perror("malloc for altstack");
		exit(1);
	}
	ss.ss_size = SIGSTKSZ;
	ss.ss_flags = 0;

	if (sigaltstack(&ss, NULL) < 0) {
		perror("sigaltstack");
		exit(1);
	}

	struct sigaction sa;
	sa.sa_handler = handler;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = SA_RESTART | SA_NOCLDSTOP | SA_ONSTACK;
	if (sigaction(SIGCHLD, &sa, NULL) < 0) {
		perror("sigaction");
		exit(1);
	}
}

int
main(void)
{
	init_shell();

	// pid_t shell_pgid = getpid();
	// setpgid(0, shell_pgid);

	inicializar_handler();

	run_shell();

	return 0;
}
