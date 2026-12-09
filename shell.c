/*
Project 1
Julian Howard



*/

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>

#define MAX_COMMAND_LINE_LEN 1024
#define MAX_COMMAND_LINE_ARGS 128

volatile sig_atomic_t foreground_pid = 0;
volatile sig_atomic_t foreground_pid2 = 0;
volatile sig_atomic_t timed_out = 0;

char prompt[] = "> ";
char delimiters[] = " \t\r\n";
extern char **environ;

void handle_sigint(int sig){
  (void)sig;
  write(STDOUT_FILENO, "\n", 1);
}
void handle_timeout(int sig){
  (void)sig;
  if(foreground_pid > 0 || foreground_pid2 > 0){
    timed_out = 1;
    if(foreground_pid > 0) kill(foreground_pid, SIGKILL);
    if(foreground_pid2 > 0) kill(foreground_pid2, SIGKILL);
 
}
}

void apply_redirects(char **args){
  int cut = -1;

  for (int i = 0; args[i] != NULL; i++){
    int is_in = strcmp(args[i], "<") == 0;
    int is_out = strcmp(args[i], ">") == 0;
    int is_append = strcmp(args[i], ">>") == 0;

    if (!is_in && !is_out && !is_append){
      continue;
    }
    if (args[i + 1] == NULL){
      fprintf(stderr, "Quash: missing file name after '%s'\n", args[i]);
      _exit(1);
    }

    int fd;
    if(is_in){
      fd = open(args[i + 1], O_RDONLY);
    } else if(is_out){
      fd = open(args[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    } else {
      fd = open(args[i + 1], O_WRONLY | O_CREAT | O_APPEND, 0644);
    }
    if(fd < 0){
      perror(args[i + 1]);
      _exit(1);
    }
    if (dup2(fd, is_in ? STDIN_FILENO : STDOUT_FILENO) < 0){
      perror("dup2");
      _exit(1);
    }
    close(fd);

    if (cut < 0){
      cut = i;
    }
    i++;
  }
  if (cut >= 0){
    args[cut] = NULL;
  }
}

void exec_command(char **args){
  signal(SIGINT, SIG_DFL);
  apply_redirects(args);

  if(args[0] == NULL){
    fprintf(stderr, "Quash: no command given\n");
    _exit(1);
  }
  execvp(args[0], args);

  fprintf(stderr, "execvp() failed: %s\nAn error occurred.\n", strerror(errno));
  _exit(1);
}

void wait_foreground(pid_t pid1, pid_t pid2){
  int status;

  foreground_pid = pid1;
  foreground_pid2 = pid2;
  timed_out = 0;
  alarm(10);

  pid_t pids[2] = { pid1, pid2 };
  for(int i = 0; i < 2; i++){
    if(pids[i] <= 0){
      continue;
    }
    while(waitpid(pids[i], &status, 0) < 0){
      if(errno != EINTR){
        perror("waitpid");
        break;
      }
    }
  }

  alarm(0);
  foreground_pid = 0;
  foreground_pid2 = 0;

  if(timed_out){
    fprintf(stderr, "Quash: foreground process timed out after 10 seconds\n");
  }
}




int main() {

  


    signal(SIGINT, handle_sigint);
    signal(SIGALRM, handle_timeout);

    // Stores the string typed into the command line.
    char command_line[MAX_COMMAND_LINE_LEN];
    char cmd_bak[MAX_COMMAND_LINE_LEN];
  
    // Stores the tokenized command line input.
    char *arguments[MAX_COMMAND_LINE_ARGS];
    	
    while (true) {
      
        do{ 
            // Print the shell prompt.
            char cwd[MAX_COMMAND_LINE_LEN];
              if (getcwd(cwd, sizeof(cwd)) != NULL){

              printf("%s> ", cwd);
            }else{
              perror("getcwd");
              printf(">");
            }
            fflush(stdout);

            // Read input from stdin and store it in command_line. If there's an
            // error, exit immediately. (If you want to learn more about this line,
            // you can Google "man fgets")
        
            if ((fgets(command_line, MAX_COMMAND_LINE_LEN, stdin) == NULL) && ferror(stdin)) {
                fprintf(stderr, "fgets error");
                exit(0);
            }
 
        }while(command_line[0] == 0x0A);  // while just ENTER pressed
        command_line[strcspn(command_line, "\n")] = '\0';
      
        // If the user input was EOF (ctrl+d), exit the shell.
        if (feof(stdin)) {
            printf("\n");
            fflush(stdout);
            fflush(stderr);
            return 0;
        }

        // TODO:
        // 
        
			  // 0. Modify the prompt to print the current working directory
			  
			
        // 1. Tokenize the command line input (split it on whitespace)
        bool background = false;

        size_t len = strlen(command_line);
        if(len > 0 && command_line[len-1] == '&'){
          background = true;
          command_line[len - 1] = '\0';
        }


        int argc = 0;
        char *token = strtok(command_line, delimiters);

        while (token != NULL && argc < MAX_COMMAND_LINE_ARGS -  1){
          size_t tlen = strlen(token);
          if(tlen >= 2 && (token[0] == '"' || token[0] == '\'') && token[tlen - 1] == token[0]){
            token[tlen - 1] = '\0';
            token++;
          }
          if(token[0] == '$'){
            char *value = getenv(token + 1);

            if(value != NULL){
              arguments[argc] = value;
            } else {
              arguments[argc] = "";
            }
          } else {
            arguments[argc] = token;
          }
          argc++;
          token = strtok(NULL, delimiters);
        }

        arguments[argc] = NULL;

      
        // 2. Implement Built-In Commands
        if (argc == 0){
          continue;
        }

        //exit
        if(strcmp(arguments[0],"exit") == 0){
          exit(0);
        }

        //pwd
        if(strcmp(arguments[0], "pwd") == 0){
          char cwd[MAX_COMMAND_LINE_LEN];

          if (getcwd(cwd, sizeof(cwd)) != NULL){
            printf("%s\n", cwd);
          } else {
            perror("getcwd");
          }
          continue;
        }

        //cd 
        if(strcmp(arguments[0], "cd") == 0){
          const char *path;

          if(arguments[1] == NULL){
            path = getenv("HOME");
          } else {
            path = arguments[1];
          }
          if(path == NULL){
            fprintf(stderr, "cd: HOME not set\n");
          } else if (chdir(path) != 0){
            perror("cd");
          }
          continue;
        }

        //echo
        if (strcmp(arguments[0], "echo") == 0){
          for(int i = 1; i < argc; i++){
            if (i > 1){
              printf(" ");
            }
            printf("%s", arguments[i]);
          }
          printf("\n");
          continue;
        }

        //setenv
        if(strcmp(arguments[0], "setenv") == 0){
          if(arguments[1] == NULL){
            fprintf(stderr, "Usage: setenv NAME=VALUE or setenv NAME VALUE\n");
            continue;
          }
          char *equals = strchr(arguments[1], '=');

          if(equals != NULL){
            *equals = '\0';

            if(equals == arguments[1] || setenv(arguments[1], equals + 1, 1) != 0){
              perror("setenv");
            }
          } else if (arguments[2] != NULL){
            if(setenv(arguments[1], arguments[2], 1) != 0){
              perror("setenv");
            }
          } else {
            fprintf(stderr, "Usage: setenv NAME=VALUE or setenv NAME VALUE\n");
          }
          continue;
        }

        //env 
        if(strcmp(arguments[0], "env") == 0){
          if(arguments[1] != NULL){
            char *value = getenv(arguments[1]);

            if(value != NULL){
              printf("%s\n", value);
            } else {
              fprintf(stderr, "env: %s not found\n", arguments[1]);
            }
          } else {
            for(char **env = environ; *env != NULL; env++){
              printf("%s\n", *env);
            }
          }
          continue;
        }
      
    
                // 3. Pipe: cmd1 args | cmd2 args
        int pipe_at = -1;
        for(int i = 0; i < argc; i++){
          if(strcmp(arguments[i], "|") == 0){
            pipe_at = i;
            break;
          }
        }

        if(pipe_at >= 0){
          char **left = arguments;
          char **right = &arguments[pipe_at + 1];
          arguments[pipe_at] = NULL;

          if(left[0] == NULL || right[0] == NULL){
            fprintf(stderr, "Quash: invalid pipe\n");
            continue;
          }

          int fds[2];
          if(pipe(fds) < 0){
            perror("pipe");
            continue;
          }

          pid_t pid1 = fork();
          if(pid1 < 0){
            perror("fork");
            close(fds[0]); close(fds[1]);
            continue;
          }
          if(pid1 == 0){
            dup2(fds[1], STDOUT_FILENO);   // left side writes into pipe
            close(fds[0]); close(fds[1]);
            exec_command(left);
          }

          pid_t pid2 = fork();
          if(pid2 < 0){
            perror("fork");
            close(fds[0]); close(fds[1]);
            waitpid(pid1, NULL, 0);
            continue;
          }
          if(pid2 == 0){
            dup2(fds[0], STDIN_FILENO);    // right side reads from pipe
            close(fds[0]); close(fds[1]);
            exec_command(right);
          }

          close(fds[0]); close(fds[1]);    // parent must close both ends

          if(!background){
            wait_foreground(pid1, pid2);
          }
          continue;
        }

        // 4. Single command (with optional < or > redirection)
        pid_t pid = fork();

        if (pid < 0){
          perror("fork");
          continue;
        }

        if (pid == 0){
          exec_command(arguments);
        }

        // 5. Parent waits unless it's a background process
        if (!background){
          wait_foreground(pid, 0);
        }
      
        // Hints (put these into Google):
        // man fork
        // man execvp
        // man wait
        // man strtok
        // man environ
        // man signals
        
        // Extra Credit
        // man dup2
        // man open
        // man pipes
    }
    // This should never be reached.
    return -1;
}