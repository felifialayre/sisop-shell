#include "exec.h"
#include "parsing.h"

// sets "key" with the key part of "arg"
// and null-terminates it
//
// Example:
//  - KEY=value
//  arg = ['K', 'E', 'Y', '=', 'v', 'a', 'l', 'u', 'e', '\0']
//  key = "KEY"
//
static void
get_environ_key(char *arg, char *key)
{
	int i;
	for (i = 0; arg[i] != '='; i++)
		key[i] = arg[i];

	key[i] = END_STRING;
}

// sets "value" with the value part of "arg"
// and null-terminates it
// "idx" should be the index in "arg" where "=" char
// resides
//
// Example:
//  - KEY=value
//  arg = ['K', 'E', 'Y', '=', 'v', 'a', 'l', 'u', 'e', '\0']
//  value = "value"
//
static void
get_environ_value(char *arg, char *value, int idx)
{
	size_t i, j;
	for (i = (idx + 1), j = 0; i < strlen(arg); i++, j++)
		value[j] = arg[i];

	value[j] = END_STRING;
}

// sets the environment variables received
// in the command line
//
// Hints:
// - use 'block_contains()' to
// 	get the index where the '=' is
// - 'get_environ_*()' can be useful here
static void
set_environ_vars(char **eargv, int eargc)
{
	int index_equal;
	char *key;
	char *value;
	for (int i = 0; i < eargc; i++) {
		//Buscamos el signo '='
		index_equal = block_contains(eargv[i], '=');

		if (index_equal == -1) continue;

		//Guardamos la clave de la variable de entorno
		key = malloc(index_equal + 1);
		get_environ_key(eargv[i], key);

		//Guardamos el valor que se le asigna a la variable de entorno
		value = malloc(strlen(eargv[i]) - index_equal + 2);
		get_environ_value(eargv[i], value, index_equal);

		setenv(key, value, 1);
		free(key);
		free(value);
	}
}

// opens the file in which the stdin/stdout/stderr
// flow will be redirected, and returns
// the file descriptor
//
// Find out what permissions it needs.
// Does it have to be closed after the execve(2) call?
//
// Hints:
// - if O_CREAT is used, add S_IWUSR and S_IRUSR
// 	to make it a readable normal file
static int
open_redir_fd(char *file, int flags)
{
	int nuevo_fd;
	if (flags & O_CREAT){
		nuevo_fd = open(file, flags, S_IWUSR | S_IRUSR);
	} else {
		nuevo_fd = open(file, flags);
	}
	return nuevo_fd;
}
// executes a command - does not return
//
// Hint:
// - check how the 'cmd' structs are defined
// 	in types.h
// - casting could be a good option
void
exec_cmd(struct cmd *cmd)
{
	// To be used in the different cases
	struct execcmd *e;
	struct backcmd *b;
	struct execcmd *r;
	struct pipecmd *p;

	switch (cmd->type) {
	case EXEC:
		e = (struct execcmd*) cmd;
		set_environ_vars(e->eargv, e->eargc);
		execvp(e->argv[0], e->argv);
		exit(-1);
		break;
	case BACK: {
		// runs a command in background
		//
		// Your code here
		printf("Background process are not yet implemented\n");
		exit(-1);
		break;
	}

	case REDIR: {
		int fd_redir;
		r = (struct execcmd*) cmd;
		if (strlen(r->out_file) > 0){
			fd_redir = open_redir_fd(r->out_file,O_CREAT | O_WRONLY | O_TRUNC);
			if (fd_redir < 0) exit(-1);
			dup2(fd_redir, 1);
		}

		if (strlen(r->err_file) > 0) {
			if (strcmp(r->err_file, "&1") == 0){
				dup2(STDOUT_FILENO, STDERR_FILENO);
			} else {
				fd_redir = open_redir_fd(r->err_file, O_CREAT | O_WRONLY | O_TRUNC);
				if (fd_redir < 0) exit(-1);
				dup2(fd_redir, STDERR_FILENO);
			}
			dup2(fd_redir, 2);
		}

		if (strlen(r->in_file) > 0){
			fd_redir = open_redir_fd(r->in_file, O_RDONLY);
			if (fd_redir < 0) exit(-1);
			dup2(fd_redir, STDIN_FILENO);
		}
		close(fd_redir);

		execvp(r->argv[0], r->argv);
		perror("execvp failed");
		exit(-1);
		break;
	}

	case PIPE: {
		// pipes two commands
		//
		// Your code here
		// free the memory allocated
		// for the pipe tree structure
		int fd[2];
		p = (struct pipecmd*) cmd;
		//struct execcmd *nuevo;

		pipe(fd);
		pid_t pid_izq = fork();
		pid_t pid_der;

		if (pid_izq == 0){
			//hijo "izquiedo"
			close(fd[READ]);
			dup2(fd[WRITE], WRITE);
			//nuevo = (struct execcmd*) p->leftcmd;
			//execvp(nuevo->argv[0],nuevo->argv);
			close(fd[WRITE]);
			exec_cmd(p->leftcmd);

			exit(-1);
		}
			//padre
		pid_der = fork();
		if (pid_der == 0){
			//hijo "derecho"
			close(fd[WRITE]);
			dup2(fd[READ], READ);
			close(fd[READ]);
			exec_cmd(p->rightcmd);
			exit(0);
		}
		close(fd[READ]);
		close(fd[WRITE]);
		waitpid(pid_izq, NULL, 0);
		waitpid(pid_der, NULL, 0);
		free_command(cmd);
		exit(0);
		break;
		}
	}
}

