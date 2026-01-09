// SPDX-License-Identifier: BSD-3-Clause

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <limits.h>

#include <fcntl.h>
#include <unistd.h>

#include "cmd.h"
#include "utils.h"

#define READ		0
#define WRITE		1

/**
 * Internal change-directory command.
 */
static bool shell_cd(word_t *dir)
{
	/* TODO: Execute cd. */
	char* p_dir = get_word(dir);
	int ret = chdir(p_dir);
	free(p_dir);

	if (ret != 0) {
		perror("cd");
		//fprintf(stderr, "no such file or directory\n");
		return false;
	}
	return true;
}

/**
 * Internal exit/quit command.
 */
static int shell_exit(void)
{
	/* TODO: Execute exit/quit. */
	return SHELL_EXIT;
}

/**
 * Parse a simple command (internal, environment variable assignment,
 * external command).
 */
static int parse_simple(simple_command_t *s, int level, command_t *father)
{
	/* TODO: Sanity checks. */
	if (!s)
		return 1;

	if (!(s->verb))
		return 1;

	/* TODO: If builtin command, execute the command. */
	char* num = get_word(s->verb);
	if (!strcmp(num, "cd")) {
		free(num);
		if (!(s->params))
			return 0;

		if (s->params != NULL && s->params->next_word != NULL)
			return 0;
		if (shell_cd(s->params))
			return 0;
		else 
			return 1;
	}

	if (!strcmp(num, "exit") || !strcmp(num, "quit")) {
		free(num);
		return shell_exit();
	}

	if (!strcmp(num, "pwd")) {
		free(num);
		char buf[PATH_MAX];
		char* ret = getcwd(buf, PATH_MAX);
		if (!ret) {
			perror("pwd");
			return 1;
		} else {
			printf("%s\n", ret);
			return 0;
		}
	}

	free(num);
	/* TODO: If variable assignment, execute the assignment and return
	 * the exit status.
	 */
	char* var = get_word(s->verb);//imi da tot "NUME=jo do"
	if (!var)
		return 1;

	char* poz = strchr(var, '=');
	if (poz) {
		*poz = '\0';
		poz++;
		char* nume = var;
		char* val = poz;

		if (nume[0] == '\0') {
			free(var);
			return 1;
		}

		if (setenv(nume, val, 1) < 0) {
			free(var);
			return 1;
		}
		free(var);
		return 0;
	}
	free(var);
	/* TODO: If external command:
	 *   1. Fork new process
	 *     2c. Perform redirections in child
	 *     3c. Load executable in child
	 *   2. Wait for child
	 *   3. Return exit status
	 */


}

/**
 * Process two commands in parallel, by creating two children.
 */
static bool run_in_parallel(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Execute cmd1 and cmd2 simultaneously. */
	pid_t c1 = fork();

	if (c1 < 0) {
		perror("fork");
		return false;
	}

	if (c1 == 0) {
		int ret_c1 = parse_command(cmd1, level + 1, father);
		exit(ret_c1);
	}

	if (c2 < 0) {
		perror("fork");
		return false;
	}

	if (c2 == 0) {
		int ret_c2 = parse_command(cmd2, level + 1, father);
		exit(ret_c2);
	}

	int stare1, stare2;
	waitpid(c1, &stare1, 0);
	waitpid(c2, &stare2, 0);

	return true;
}

/**
 * Run commands by creating an anonymous pipe (cmd1 | cmd2).
 */
static bool run_on_pipe(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Redirect the output of cmd1 to the input of cmd2. */
	int fd[2];

	if (pipe(fd) < 0) {
		perror("pipe");
		return false;
	}

	pid_t c1 = fork();

	if (c1 < 0) {
		perror("fork");
		close(fd[0]);
		close(fd[1]);
		return false;
	}

	if (c1 == 0) {
		close(fd[0]);//capat citire
		dup2(fd[1], STDOUT_FILENO);
		close(fd[1]);

		int ret_c1 = parse_command(cmd1, level + 1, father);
		exit(ret_c1);
	}

	pid_t c2 = fork();
	if (c2 < 0) {
		perror("fork");
		close(fd[0]);
		close(fd[1]);
		return false;
	}

	if (c2 == 0) {
		close(fd[1]);//capat scriere
		dup2(fd[0], STDIN_FILENO);
		close(fd[0]);

		int ret_c2 = parse_command(cmd2, level + 1, father);
		exit(ret_c2);
	}

	//inchid capetele si in parinte
	close(fd[0]);
	close(fd[1]);

	int stare1, stare2;
	waitpid(c1, &stare1, 0);
	waitpid(c2, &stare2, 0);

	return true;
}

/**
 * Parse and execute a command.
 */
int parse_command(command_t *c, int level, command_t *father)
{
	/* TODO: sanity checks */

	if (c->op == OP_NONE) {
		/* TODO: Execute a simple command. */

		return 0; /* TODO: Replace with actual exit code of command. */
	}

	switch (c->op) {
	case OP_SEQUENTIAL:
		/* TODO: Execute the commands one after the other. */
		break;

	case OP_PARALLEL:
		/* TODO: Execute the commands simultaneously. */
		break;

	case OP_CONDITIONAL_NZERO:
		/* TODO: Execute the second command only if the first one
		 * returns non zero.
		 */
		break;

	case OP_CONDITIONAL_ZERO:
		/* TODO: Execute the second command only if the first one
		 * returns zero.
		 */
		break;

	case OP_PIPE:
		/* TODO: Redirect the output of the first command to the
		 * input of the second.
		 */
		break;

	default:
		return SHELL_EXIT;
	}

	return 0; /* TODO: Replace with actual exit code of command. */
}
