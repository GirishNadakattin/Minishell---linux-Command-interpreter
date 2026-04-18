#include "header.h"

/*builtin commands*/
char *builtins[] = {"echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
                            "set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
                            "exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help","jobs","fg","bg", NULL};

//structure array declaration
struct stop arr[50] = {0};

//to access external cmds
extern char *ext_cmd[152];

char command[25];

extern int status;
extern int ind;
extern int pid;

//get cmd fun def
char *get_command(char *input_string)
{
        //char command[10];

        int i=0;
        while(input_string[i])
        {
                command[i] = input_string[i];
                if(input_string[i] == ' ')
                {
                        command[i] = '\0';
                        break;
                }
                i++;
        }
        command[i] = '\0';
        return command;
}


//to store external cmd in 2d array
void extract_external_commands(char **external_commands)
{
        FILE *fptr = fopen("ext_commands.txt","r");

        /*if(fptr == NULL)
        {
                printf("file open failed\n");
                return 1;
        }*/

        int i = 0,len = 0;
        char temp[100];
        char ch;

        while((ch = getc(fptr)) != EOF)
        {

                if(ch == '\n')
                {
                        external_commands[i] = malloc(len+1);

                        for(int j=0;j<len;j++)
                        {
                                external_commands[i][j] = temp[j];
                        }

                        external_commands[i][len] = '\0';

                        i++;
                        len = 0;
                }
                else
                {
                        temp[len] = ch;
                        len++;
                }
        }

        external_commands[i] = NULL;
        fclose(fptr);
}


//checking cmd type internal or external
int check_command_type(char *command)
{
        for(int i=0;builtins[i] != NULL ;i++)
        {
                if((strcmp(command,builtins[i])) == 0)
                {
                        return BUILTIN;
                }
        }

        for(int i=0;ext_cmd[i] != NULL ;i++)
        {
                if((strcmp(command,ext_cmd[i])) == 0)
                {
                        return EXTERNAL;
                }
        }

        return NO_COMMAND;
}


//execute internal cmd
void execute_internal_commands(char *input_string)
{
//      if((strcmp(input_string,"exit")) == 0)
        if((strncmp(input_string, "exit", 4) == 0) && (input_string[4] == ' ' || input_string[4] == '\0' || input_string[4] == '\n'))
        {
                exit(0);
        }
        else if((strcmp(input_string,"pwd")) == 0)
        {
                char buff[50];
                getcwd(buff,50);//to get current working directory
                printf("%s\n",buff);
        }
        else if((strncmp(input_string,"cd",2)) == 0)
        {
                char buff1[50];
                getcwd(buff1,50);//store old working directory

                chdir(input_string + 3);//to change directory

                char buff2[50];
                getcwd(buff2,50);//store current working directory

                if(strcmp(buff1,buff2) == 0)
                {
                        printf("directory not changed\n");
                }
        }
        else if((strcmp(input_string,"echo $$")) == 0)
        {
                printf("%d\n",getpid());
        }
        else if((strcmp(input_string,"echo $?")) == 0)
        {
                if(WIFEXITED(status))
                {
                        printf("%d\n",WEXITSTATUS(status));
                }
                else
                {
                        printf("121\n");
                }
        }
        else if((strcmp(input_string,"echo $SHELL")) == 0)
        {
                printf("%s\n",getenv("SHELL"));
        }
        else if((strcmp(input_string,"jobs")) == 0)
        {
                for(int i=0;i<ind;i++)
                {

                        printf("[%d] Stopped  %s\n", i + 1, arr[i].name);
                }

        }
        else if((strcmp(input_string,"fg")) == 0)
        {
                printf("%s\n", arr[ind-1].name);
                kill(arr[ind-1].spid,SIGCONT);
                waitpid(arr[ind-1].spid,&status,WUNTRACED);
                ind--;
                pid=0;


        }
        else if((strcmp(input_string,"bg")) == 0)
        {
                printf("%s\n", arr[ind-1].name);
                signal(SIGCHLD,signal_handler);
                kill(arr[ind-1].spid,SIGCONT);
                ind--;
                pid=0;
        }

}


//execute external cmd
void execute_external_commands(char *input_string)
{

        //step 1 : convert 1d array to 2d array by allocating memory dynamically
        int i=0;
        int row=0,col=0;

        while(input_string[i])
        {
                if(input_string[i] != ' ' && (i == 0 || input_string[i-1] == ' '))
                {
                        row++;
                }
                i++;
        }


        char **argv = malloc((row+1) * sizeof(char *));
        i=0;
        row=0;

        while(input_string[i])
        {
                if(input_string[i] != ' ')
                {
                        int start = i;
                        col = 0;

                        while(input_string[i]  != ' ' && input_string[i] != '\0')
                        {
                                col++;
                                i++;
                        }

                        argv[row] = malloc(col + 1);

                        for(int j=0;j<col;j++)
                        {
                                argv[row][j] = input_string[start + j];
                        }
                        argv[row][col] = '\0';
                        row++;
                }
                else
                {
                        i++;
                }
        }
        argv[row] = NULL;



        //step 2 : check pipe is present or not

        int pipe_present = 0;
        int k=0;
        for(int i = 0; argv[i]; i++)
        {
                if(strcmp(argv[i], "|") == 0)
                {
                        pipe_present = 1;
                        break;
                }
        }



        if(pipe_present == 0)
        {
                int ret = execvp(argv[0],argv);
                if(ret == -1)
                {
                        perror("execvp failed\n");
                }
                exit(1);

        }
        else
        {
                int argc = 0;
                while(argv[argc])
                {
                        argc++;
                }

                int arr1[argc];
                arr1[0] = 0;
                int index=1,count =0,i;

                for(i=0;i<argc;i++)
                {
                        if((strcmp(argv[i],"|"))==0)
                        {
                                argv[i] = NULL;
                                arr1[index] = i+1;
                                count++;
                                index++;
                        }
                }

                int fd[2];
                int saved_stdin = dup(0);
                int pid;

                for(int i=0;i<=count;i++)
                {
                        if(i!=count)
                        {
                                pipe(fd);

                        }

                        pid = fork();

                        if(pid == 0)
                        {
                                if(i!=count)
                                {
                                        dup2(fd[1],1);
                                        close(fd[1]);
                                }
                                execvp(argv[arr1[i]],argv+arr1[i]);
                        }
                        else
                        {
//                              printf("pid - > %d\n",pid);

                                if(i!=count)
                                {
                                        dup2(fd[0],0);
                                        close(fd[0]);
                                        close(fd[1]);
                                }
                        //      wait(NULL);
                                /*int status;
                                for(int i=0;i<=count;i++)
                                {
                                        wait(&status);
                                }

                                dup2(saved_stdin,0);
                                close(saved_stdin);*/
                        }
                }

                int status;
                for(int i=0;i<=count;i++)
                {

                        int ret = wait(&status);
//                      printf("ret -> %d\n",ret);
                }

                dup2(saved_stdin,0);
                close(saved_stdin);

        }

        input_string = '\0';
}
