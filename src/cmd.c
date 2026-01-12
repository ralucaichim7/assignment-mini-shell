// SPDX-License-Identifier: BSD-3-Clause

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <limits.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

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
	if (dir != NULL && dir->next_word != NULL)
		return true;

	char *p_dir = get_word(dir);
	int ret = chdir(p_dir);

	free(p_dir);

	if (ret != 0) {
		fprintf(stderr, "no such file or directory\n");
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
	char *var = get_word(s->verb);

	//cd
	if (strcmp(var, "cd") == 0) {
		//save descriptori originali
		int d_out = dup(STDOUT_FILENO);
		int d_err = dup(STDERR_FILENO);

		if (s->out) {
			char *f = get_word(s->out);
			int flags = O_WRONLY | O_CREAT;

			if (s->io_flags & IO_OUT_APPEND)
				flags |= O_APPEND;
			else
				flags |= O_TRUNC;

			int fd = open(f, flags, 0644);

			free(f);
			if (fd >= 0) {
				dup2(fd, STDOUT_FILENO);
				close(fd);
			}
		}

		if (s->err) {
			char *f = get_word(s->err);
			int flags = O_WRONLY | O_CREAT;

			if (s->io_flags & IO_ERR_APPEND)
				flags |= O_APPEND;
			else
				flags |= O_TRUNC;

			int fd = open(f, flags, 0644);

			free(f);
			if (fd >= 0) {
				dup2(fd, STDERR_FILENO);
				close(fd);
			}
		}

		int ret = shell_cd(s->params);

		///descriptorii originali ca sa nu stric shell-ul
		dup2(d_out, STDOUT_FILENO);
		dup2(d_err, STDERR_FILENO);
		close(d_out);
		close(d_err);

		free(var);
		if (ret)
			return 0;
		else
			return 1;
	}

	if (!strcmp(var, "exit") || !strcmp(var, "quit")) {
		free(var);
		return shell_exit();
	}

	/* TODO: If variable assignment, execute the assignment and return
	 * the exit status.
	 */
	if (!var)
		return 1;

	char *poz = strchr(var, '=');

	if (poz) {
		*poz = '\0';
		poz++;
		char *nume = var;
		char *val = poz;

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

	/* TODO: If external command:
	 *   1. Fork new process
	 *     2c. Perform redirections in child
	 *     3c. Load executable in child
	 *   2. Wait for child
	 *   3. Return exit status
	 */
	pid_t p = fork();

	if (p < 0) {
		perror("fork");
		free(var);
		return 1;
	}

	if (p == 0) {
		if (s->in) {//<
			char *in = get_word(s->in);

			if (!in)
				exit(EXIT_FAILURE);

			int fd1 = open(in, O_RDONLY);

			if (fd1 < 0) {
				perror("open");
				free(in);
				exit(EXIT_FAILURE);
			}

			if (dup2(fd1, STDIN_FILENO) < 0) {
				perror("dup2");
				close(fd1);
				free(in);
				exit(EXIT_FAILURE);
			}

			close(fd1);
			free(in);
		}

		char *out = NULL;

		if (s->out) {//>
			out = get_word(s->out);
			if (!out)
				exit(EXIT_FAILURE);

			int flags = O_WRONLY | O_CREAT;

			if (s->io_flags & IO_OUT_APPEND)
				flags |= O_APPEND;
			else
				flags |= O_TRUNC;

			int fd2 = open(out, flags, 0644);

			if (fd2 < 0) {
				perror("open");
				free(out);
				exit(EXIT_FAILURE);
			}

			if (dup2(fd2, STDOUT_FILENO) < 0) {
				perror("dup2");
				close(fd2);
				free(out);
				exit(EXIT_FAILURE);
			}
			close(fd2);
		}

		if (s->err) {
			char *err = get_word(s->err);

			if (!err) {
				if (out)
					free(out);
				exit(EXIT_FAILURE);
			}

			if (out != NULL && strcmp(out, err) == 0) {
				if (dup2(STDOUT_FILENO, STDERR_FILENO) < 0) {
					perror("dup2");
					free(err);
					if (out)
						free(out);
					exit(EXIT_FAILURE);
				}
			} else {
				int flags = O_WRONLY | O_CREAT;

				if (s->io_flags & IO_ERR_APPEND)
					flags |= O_APPEND;
				else
					flags |= O_TRUNC;

				int fd3 = open(err, flags, 0644);

				if (fd3 < 0) {
					perror("open err");
					free(err);
					if (out)
						free(out);
					exit(EXIT_FAILURE);
				}

				if (dup2(fd3, STDERR_FILENO) < 0) {
					perror("dup2");
					close(fd3);
					free(err);
					if (out)
						free(out);
					exit(EXIT_FAILURE);
				}
				close(fd3);
			}
			free(err);
		}

		if (out)
			free(out);
		free(var);

		int size;
		char **argv = get_argv(s, &size);

		execvp(argv[0], argv);

		fprintf(stderr, "Execution failed for '%s'\n", argv[0]);

		for (int i = 0; i < size; i++)
			free(argv[i]);
		free(argv);

		exit(127);
	}
	free(var);

	int status;

	if (waitpid(p, &status, 0) < 0)
		return 1;

	if (WIFEXITED(status))
		return WEXITSTATUS(status);

	return 1;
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

	pid_t c2 = fork();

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

	int r1 = 1;
	int r2 = 1;

	if (WIFEXITED(stare1))
		r1 = WEXITSTATUS(stare1);

	if (WIFEXITED(stare2))
		r2 = WEXITSTATUS(stare2);

	return (r1 == 0 && r2 == 0);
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

		exit(parse_command(cmd1, level + 1, father));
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

		exit(parse_command(cmd2, level + 1, father));
	}

	//inchid capetele si in parinte
	close(fd[0]);
	close(fd[1]);

	int stare1, stare2;

	waitpid(c1, &stare1, 0);
	waitpid(c2, &stare2, 0);

	int e2 = 1;

	if (WIFEXITED(stare2))
		e2 = WEXITSTATUS(stare2);

	return (e2 == 0);
}

/**
 * Parse and execute a command.
 */
int parse_command(command_t *c, int level, command_t *father)
{
	/* TODO: sanity checks */

	if (c->op == OP_NONE)
		return parse_simple(c->scmd, level + 1, father);

	switch (c->op) {
	case OP_SEQUENTIAL: {
		/* TODO: Execute the commands one after the other. */
		int rs1 = parse_command(c->cmd1, level + 1, father);

		if (rs1 == SHELL_EXIT)
			return SHELL_EXIT;

		int rs2 = parse_command(c->cmd2, level + 1, father);
			return rs2;

		break;
	}

	case OP_PARALLEL: {
		/* TODO: Execute the commands simultaneously. */
		bool rp = run_in_parallel(c->cmd1, c->cmd2, level + 1, father);

		if (rp)
			return 0;
		else
			return 1;
		break;
	}

	case OP_CONDITIONAL_NZERO: {
		/* TODO: Execute the second command only if the first one
		 * returns non zero.
		 */
		int rcn1 = parse_command(c->cmd1, level + 1, father);

		if (rcn1 == SHELL_EXIT)
			return SHELL_EXIT;

		if (rcn1 != 0) {
			int rcn2 = parse_command(c->cmd2, level + 1, father);
			return rcn2;
		} else {
			return 0;
		}
		break;
	}

	case OP_CONDITIONAL_ZERO: {
		/* TODO: Execute the second command only if the first one
		 * returns zero.
		 */
		int rcz1 = parse_command(c->cmd1, level + 1, father);

		if (rcz1 == SHELL_EXIT)
			return SHELL_EXIT;

		if (rcz1 == 0) {
			int rcz2 = parse_command(c->cmd2, level + 1, father);
			return rcz2;
		} else {
			return rcz1;
		}
		break;
	}

	case OP_PIPE: {
		/* TODO: Redirect the output of the first command to the
		 * input of the second.
		 */
		bool s = run_on_pipe(c->cmd1, c->cmd2, level + 1, father);

		if (s)
			return 0;
		else
			return 1;
		break;
	}
	default:
		return SHELL_EXIT;
	}
}
