#include"header.h"

extern struct stop arr[50];
char *ext_cmd[152];
extern char prompt[25];
extern char input_string[25];
int ind = 0;
int pid = 0;
int status;

void signal_handler(int signum)
{
        if(signum == SIGINT)
        {
                if(pid == 0)
                {
                        printf("%s",prompt);
                        fflush(stdout);
                }

        }
        else if(signum == SIGTSTP)
        {
                if(pid == 0)
                {
                        printf("%s",prompt);
                        fflush(stdout);
                }
                else
                {

                        arr[ind].spid = pid;
                        strcpy(arr[ind].name,input_string);
                        ind++;
                }

        }
        else if(signum == SIGCHLD)
        {
                waitpid(-1,&status,WNOHANG);
        }
}


void scan_input(char *prompt,char *input_string)
{
        signal(SIGINT,signal_handler);
        signal(SIGTSTP,signal_handler);
        extract_external_commands(ext_cmd);
        while(1)
        {
                printf("%s",prompt);
                scanf("%[^\n]",input_string);
                getchar();

		if(input_string[0] == '\0')
		{
			continue;
		}

                //PS1
                if((strncmp(input_string,"PS1=",4))==0)
                {
                        if(input_string[4] != ' ')
                        {
                                strcpy(prompt,input_string+4);
                                continue;
                        }
                        else
                        {
                                printf("Space encountered after = ");
                        }
                }

                //get cmd
                char *cmd = get_command(input_string);

                //check cmd type
                int type = check_command_type(cmd);

                if(type == BUILTIN)
                {
                        //internal
                        execute_internal_commands(input_string);

                }
                else if(type == EXTERNAL)
                {
                        //external

                        pid = fork();
                        if(pid == -1)
                        {
                                perror("fork failed\n");
                                return;
                        }

                        if(pid == 0)
                        {
                                signal(SIGINT,SIG_DFL);
                                signal(SIGTSTP,SIG_DFL);

                                execute_external_commands(input_string);
                                exit(0);

                        }
                        else
                        {


                                int ret = waitpid(pid,&status,WUNTRACED);
                                pid=0;


                        }

                }
                else if(type == NO_COMMAND)
                {
                        //no command
                //              printf("minishell : %s: command not found\n",cmd);


                }
                memset(input_string,'\0',sizeof(input_string));

        }
}
