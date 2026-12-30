#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <string.h> // Pour la manipulation de chaines (strtok)
#include <stdbool.h> // Pour utiliser des booleens
#include <fcntl.h>    // open + flags (O_WRONLY, O_CREAT, O_TRUNC...)>
#include <sys/stat.h> // mode (0644...)

bool handle_builtin(char **args) {
    if (strcmp(args[0],"cd") == 0)
    {
        if(args[1] == NULL)
        {
           printf("cd <directory>\n");
        }
        else if(chdir(args[1]) != 0){
            //perror ajoute automatiquement un message d'erreur(exp:no such file or directory)
            perror("cd");
        }
        return true;
    }

    else if (strcmp(args[0], "help") == 0) {
        printf(
            "\n"
            "Available commands: \n"
                "\t ls [options] [path]     - List directory contents\n"
                "\t pwd                     - Print current working directory\n"
                "\t mkdir <dir>             - Create a new directory\n"
                "\t rm <file>               - Remove a file\n"
                "\t cat <file>              - Display file contents\n"
                "\t echo <text>             - Print text to terminal\n"
                "\t date                    - Show current date and time\n\n"

            "Built-in commands:\n"
                "\t cd <directory>          - Change current directory\n"
                "\t help                    - Show this help message\n"
                "\t exit                    - Quit the mini-shell\n"
            "\n"
            );
        return true;
    }
    else if (strcmp(args[0], "exit") == 0) {
        printf("Goodbye!\n");
        exit(0);
    }

    return false; //ce n'est pas une fonction interne, c'est la partie de Ali
}


// ============================= bloque de fonctions bonus ========================================================
void gerer_redirections(char ** args){
    for(int i = 0; args[i] != NULL; i++)
    {
        if(strcmp(args[i],">") == 0){
            if(args[i+1] == NULL){
                fprintf(stderr, "nom de fichier manquant apres '>'\n");
                exit(EXIT_FAILURE);
            }
            int fd= open(args[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644); //ouverture du fichier pour ecrire(plus de details dans le rapport)
            if(fd  == -1)
            {
                perror("open");
                exit(EXIT_FAILURE);
            }
            dup2(fd,STDOUT_FILENO); //redirection du sortie vers le fichier au lieu du stdout
            close(fd);
            args[i]=NULL;
            break;
        }
        if (strcmp(args[i], "<") == 0) {
                if(args[i+1] == NULL){
                    fprintf(stderr, "nom de fichier manquant apres '<'\n");
                    exit(EXIT_FAILURE);
                }
            int fd = open(args[i+1], O_RDONLY); //ouverture du fichier pour lire
            if (fd == -1)
            { 
                perror("open");
                exit(EXIT_FAILURE); 
            }
            dup2(fd, STDIN_FILENO); //stdin lit depuis le fichier
            close(fd);
            args[i] = NULL;
            break;
        }
    }
}

int detection_background(char ** args){
    int i = 0;
    while (args[i] != NULL) i++;  // trouver le dernier index
    if (i > 0 && strcmp(args[i-1], "&") == 0) {
        args[i-1] = NULL;
        return 1;
    }
    return 0;
}

int detection_pipe(char ** args){
    for (int i = 0; args[i] != NULL; i++) {
        if (strcmp(args[i], "|") == 0) {
            return i;
        }
    }
    return -1;
}

void execute_pipe(char ** args,int pipe_index){
    args[pipe_index] = NULL;
    char ** args1 = args;
    char ** args2 = args + pipe_index + 1;
    int fd[2];
    pipe(fd); //creation d'une pipe, fd[0] pour lecture, fd[1] pour ecriture
    pid_t pid1 = fork();
    if(pid1 == 0)
    {
        dup2(fd[1],STDOUT_FILENO); //stdout pointe sur fd[1] (le buffer du kernel)
        close(fd[0]);
        close(fd[1]);
        execvp(args1[0],args1);
        perror(args1[0]);
        exit(EXIT_FAILURE);
    }
    pid_t pid2 = fork();
    if(pid2 == 0)
    {
        dup2(fd[0],STDIN_FILENO); //stdin pointe sur fd[0] (le buffer du kernel)
        close(fd[0]);
        close(fd[1]);
        execvp(args2[0],args2);
        perror(args2[0]);
        exit(EXIT_FAILURE);
    }
    
    //fermer les pipes(non utilisé dans le pere) et attend pour les deux enfants.
    close(fd[0]);
    close(fd[1]);
    wait(NULL);
    wait(NULL);
}



// ============================= bloque de fonctions bonus ========================================================

void execute_external_command(char ** args){
    int bg = detection_background(args); //bonus
    pid_t pid=fork();
    if (pid==0){
        gerer_redirections(args); //bonus
        if (execvp(args[0],args)==-1){
            perror(args[0]);
            exit(EXIT_FAILURE);
        }
    }
    if (pid>0){
        if(!bg)
        {
            //bloque le parent jusqu'a ce que le fils termine (si pas en arriere plan)
            wait(NULL);
        }
        else{
            //sans attendre le processus fils
            printf("Pid %d lancé en arriere plan\n", pid);
        }
    }
    if(pid<0){
        perror("fork");
    }
}
int main(){
    char chaine[256];
    char* args[50];
    while(1){
        printf("minishell>");
        int i=0;
        if (fgets(chaine,sizeof(chaine) , stdin)==NULL){
            break;
        }
        chaine[strcspn(chaine,"\n")]='\0';
        char *t =strtok(chaine," ");
        while(t){
            args[i]=t;
            i++;
            t=strtok(NULL," ");
        }
        args[i]=NULL; //indispensable pour execvp

        if (i > 0){// l utilisatuer peut taper entree donc on fait rien il faut que l arg soit rempli
            // ---------------------partie bonus pipe------------------------
            int pipe_index = detection_pipe(args);
            if(pipe_index != -1)
            {
                execute_pipe(args,pipe_index);
            }
            //--------------------------------------------------------------
            else if(!handle_builtin(args)){
                execute_external_command(args);
            }
        }
    }
}


