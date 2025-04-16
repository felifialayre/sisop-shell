#include "builtin.h"
#include "string.h"
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
// returns true if the 'exit' call
// should be performed
//
// (It must not be called from here)
int
exit_shell(char *cmd)
{
    if (strcmp(cmd, "exit") == 0){
        return true;
    }
    return false;

}

// returns true if "chdir" was performed
//  this means that if 'cmd' contains:
//  1. $ cd directory (change to 'directory')
//  2. $ cd (change to $HOME)
//  it has to be executed and then return true
//
//  Remember to update the 'prompt' with the
//      new directory.
//
// Examples:
//  1. cmd = ['c','d', ' ', '/', 'b', 'i', 'n', '\0']
//  2. cmd = ['c','d', '\0']


int cd(char *cmd) {
    if (strncmp(cmd, "cd", 2) != 0 || (cmd[2] != ' ' && cmd[2] != '\0')) {
        return 0;
    }

    char *path = NULL;

    if (cmd[2] == ' ' && cmd[3] != '\0') {
        path = cmd + 3;
    } else {
        path = getenv("HOME");
    }

    if (chdir(path) == 0) {
	    char cwd[BUFLEN];
	    if (getcwd(cwd, sizeof(cwd)) != NULL)
	    	snprintf(prompt, sizeof prompt, "(%s)", cwd);
        return 1;
	}

    return 0;
}



// returns true if 'pwd' was invoked
// in the command line
//
// (It has to be executed here and then
//  return true)
int
pwd(char *cmd)
{
    if (strcmp(cmd, "pwd") == 0){
        char cwd[BUFLEN];
        if (getcwd(cwd, sizeof(cwd)) != NULL)
            printf("%s\n", cwd);
        return true;
    }
    return false;
}

// returns true if `history` was invoked
// in the command line
//
// (It has to be executed here and then
//  return true)
int
history(char *cmd)
{
    // Your code here

    return 0;
}
