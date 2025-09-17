
/*****************************************************
 * Copyright Grégory Mounié 2008-2015                *
 *           Simon Nieuviarts 2002-2009              *
 * This code is distributed under the GLPv3 licence. *
 * Ce code est distribué sous la licence GPLv3+.     *
 *****************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h> //pour verifier qu'un char est un espace ou pas 
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>


#include "variante.h"
#include "readcmd.h"
#include <wordexp.h>
#ifndef VARIANTE
#error "Variante non défini !!"
#endif

#define MAX_ARGS 10

/* Guile (1.8 and 2.0) is auto-detected by cmake */
/* To disable Scheme interpreter (Guile support), comment the
 * following lines.  You may also have to comment related pkg-config
 * lines in CMakeLists.txt.
 */

#if USE_GUILE == 1
#include <libguile.h>

int question6_executer(char *line) {
    l = parsecmd( & line);
    if (!l) {
		  
			terminate(0);
		}
	execute_command(l);
    free(l);
}
SCM executer_wrapper(SCM x)
{
        return scm_from_int(question6_executer(scm_to_locale_stringn(x, 0)));
}
#endif
void terminate(char *line) {
#if USE_GNU_READLINE == 1
	/* rl_clear_history() does not exist yet in centOS 6 */
	clear_history();
#endif
	if (line)
	  free(line);
	printf("exit\n");
	exit(0);
}

typedef struct jobs_list{
	int pid;
	char *cmd;
	struct jobs_list* next;
	
}jobs_list;


jobs_list *liste_proc_back=NULL;


void add_job(int pid, char *cmd, jobs_list **head) {
    jobs_list *new_job = malloc(sizeof(jobs_list));
    new_job->pid = pid;
    new_job->cmd = strdup(cmd); // copie + allocation d'une chaîne de char
    new_job->next = NULL;

    if (*head == NULL) {
        *head = new_job; // Initialisation de la tête de liste si elle est vide
    } else {
        jobs_list *temp = *head;
        while (temp->next != NULL) {
            temp = temp->next;
        }
        temp->next = new_job; // Ajout à la fin de la liste
    }
}

void delete_inactif(){
	jobs_list *current=liste_proc_back;
	jobs_list*previous=NULL;

	while (current!=NULL){
		//l'idée est de recuperer le pid de chacun  des procs
		//si le resultat renvoyer par waitpid(current->pid, &status, WNOHANG); 
		//alors il est a supprimer

		int status;
		pid_t result=waitpid(current->pid,&status,WNOHANG);

		if (result==-1){			
			printf("\n%d\n",current->pid);
			break;
		}else if(result==0){
			previous=current;
			current=current->next; //tjrs actif on passe au suivant
		}else{
			//Si le proc fini est au debut

			if(previous==NULL){
				liste_proc_back=current->next;
				free(current->cmd);
				free(current);
				current=liste_proc_back;
			}else{
				//suppresion est au mileu ou a la fin 
				previous->next=current->next;
				free(current->cmd);
				free(current);
				current=NULL;
				current=previous->next;
			}
			
		}
	}
}

void jobs(){
	delete_inactif();
	
	jobs_list *temp=liste_proc_back;
	//on peut utiliser unne copie ici on s'en fiche
	if (temp == NULL) {
        printf("Aucun processus en arrière-plan.\n");
        return;
    }
	while(temp!=NULL){
		printf("%d,%s\n", temp->pid,temp->cmd);
		temp=temp->next;
	}
    

	
}

char **expand_cmd(char **cmd) {
    wordexp_t p;
    int nb_elements = 0;
    char **cmd_final = NULL;
    size_t length_index = 0;
    while (cmd[nb_elements] != NULL) {
        nb_elements++;
    }
    cmd_final = malloc(sizeof(char *) * (nb_elements + 1));
    if (cmd_final == NULL) {
        return NULL;
    }
    for (int length = 0; length < nb_elements; length++) {
        if (wordexp(cmd[length], &p, 0) == 0) {
            if (p.we_wordc > 0) {
                for (size_t j = 0; j < p.we_wordc; j++) {
                    char **temp = realloc(cmd_final, sizeof(char *) * (length_index + 2));
                    if (temp == NULL) {
                        for (size_t k = 0; k < length_index; k++) {
                            free(cmd_final[k]);
                        }
                        free(cmd_final);
                        wordfree(&p);
                        return NULL;
                    }
                    cmd_final = temp;
                    cmd_final[length_index] = strdup(p.we_wordv[j]);
                    if (cmd_final[length_index] == NULL) {
                        for (size_t k = 0; k < length_index; k++) {
                            free(cmd_final[k]);
                        }
                        free(cmd_final);
                        wordfree(&p);
                        return NULL;
                    }
                    length_index++;
                }
            } else {
                cmd_final[length_index] = strdup(cmd[length]);
                if (cmd_final[length_index] == NULL) {
                    for (size_t k = 0; k < length_index; k++) {
                        free(cmd_final[k]);
                    }
                    free(cmd_final);
                    wordfree(&p);
                    return NULL;
                }
                length_index++;
            }
            wordfree(&p);
        } else {
            for (size_t k = 0; k < length_index; k++) {
                free(cmd_final[k]);
            }
            free(cmd_final);
            return NULL;
        }
    }
    cmd_final[length_index] = NULL;
    return cmd_final;
}

void execute_pipe_command(char **cmd1, char **cmd2) {
    int pipefd[2];
    pid_t pid1, pid2;

    if (pipe(pipefd) == -1) {
        perror("Erreur lors de la création du pipe");
        exit(EXIT_FAILURE);
    }

    // Premier processus
    if ((pid1 = fork()) == 0) {
        // Processus enfant pour cmd1
        close(pipefd[0]); // Ferme la lecture du pipe dans le premier processus
        dup2(pipefd[1], STDOUT_FILENO); // Redirige la sortie standard vers le pipe
        close(pipefd[1]); // Ferme l'écriture après duplication

        if (strcmp(cmd1[0], "jobs") == 0) {
            jobs(); // Appelle jobs() si la première commande est "jobs"
            exit(EXIT_SUCCESS);
        } else {
            execvp(cmd1[0], cmd1); // Exécute la première commande
            perror("Erreur lors de l'exécution de la première commande");
            exit(EXIT_FAILURE);
        }
    }

    // Deuxième processus
    if ((pid2 = fork()) == 0) {
        // Processus enfant pour cmd2
        close(pipefd[1]); // Ferme l'écriture du pipe dans le deuxième processus
        dup2(pipefd[0], STDIN_FILENO); // Redirige l'entrée standard depuis le pipe
        close(pipefd[0]); // Ferme la lecture après duplication

        if (strcmp(cmd2[0], "jobs") == 0) {
            jobs(); // Appelle jobs() si la deuxième commande est "jobs"
            exit(EXIT_SUCCESS);
        } else {
            execvp(cmd2[0], cmd2); // Exécute la deuxième commande
            perror("Erreur lors de l'exécution de la deuxième commande");
            exit(EXIT_FAILURE);
        }
    }

    // Fermeture des descripteurs de pipe dans le processus parent
    close(pipefd[0]);
    close(pipefd[1]);

    // Attendre que les deux processus enfants terminent
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);
}

int apply_redirections(struct cmdline *cmd){
    int output , input=-1;

    //REDIRECTION ENTREE INPUT
    if(cmd->in!=NULL){
        //on traite le cas de l'input redirection commande doit lire dans le fichier 

        input=open(cmd->in,O_RDONLY);
        if(input==-1){
            perror("Erreur lors l'ouverture du fichier");
            return -1;
        }

        dup2(input,STDIN_FILENO); //STDIN pour que la commande du cat lis dans le stdin 
        //dupplique le descripteur de file.txt dans le stdin pour que le cat ou autre le lise
        close(input);
    }
    //REDIRECTION DE SORTIE OUTPUT
    if(cmd->out!=NULL){
        output = open(cmd->out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (output==-1){
            perror("Erreur lors de louverture du fichier ");
            return -1;
        }

        dup2(output,STDOUT_FILENO);
        close(output);
    }

    return 0; //tout s'est bien passé on retourne à 0
}
void execute_pipe_command_multiple(int nb_seq, struct cmdline *cmd) {
    int tab_pipefd[nb_seq - 1][2];
    pid_t pid;
    // Création des pipes
    for (int i = 0; i < nb_seq - 1; i++) {
        if (pipe(tab_pipefd[i]) == -1) {
            perror("Erreur lors de la création du pipe");
            exit(EXIT_FAILURE);
        }
    }
    for (int i = 0; i < nb_seq; i++) {
        // Expansion de la commande
        char **expanded_cmd = expand_cmd(cmd->seq[i]);
        if (expanded_cmd == NULL) {
            fprintf(stderr, "Erreur lors de l'expansion de la commande.\n");
            return;
        }

        pid = fork();
        if (pid == -1) {
            perror("Erreur lors du fork");
            // Libération de la mémoire allouée pour `expanded_cmd` en cas d'erreur de fork
            for (size_t k = 0; expanded_cmd[k] != NULL; k++) {
                free(expanded_cmd[k]);
            }
            free(expanded_cmd);
            exit(EXIT_FAILURE);
        } else if (pid == 0) {
            // Processus enfant
            // Redirections pour le premier et dernier processus
            if (cmd->in != NULL && i == 0) {
                int fd_in = open(cmd->in, O_RDONLY);
                if (fd_in == -1) {
                    perror("Erreur lors de l'ouverture du fichier en entrée");
                    // Libération de la mémoire en cas d'erreur
                    for (size_t k = 0; expanded_cmd[k] != NULL; k++) {
                        free(expanded_cmd[k]);
                    }
                    free(expanded_cmd);
                    exit(EXIT_FAILURE);
                }
                dup2(fd_in, STDIN_FILENO);
                close(fd_in);
            }
            if (cmd->out != NULL && i == nb_seq - 1) {
                int fd_out = open(cmd->out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd_out == -1) {
                    perror("Erreur lors de l'ouverture du fichier en sortie");
                    // Libération de la mémoire en cas d'erreur
                    for (size_t k = 0; expanded_cmd[k] != NULL; k++) {
                        free(expanded_cmd[k]);
                    }
                    free(expanded_cmd);
                    exit(EXIT_FAILURE);
                }
                dup2(fd_out, STDOUT_FILENO);
                close(fd_out);
            }
            // Redirections pour chaque commande dans le pipeline
            if (i > 0) {
                dup2(tab_pipefd[i - 1][0], STDIN_FILENO);
            }
            if (i < nb_seq - 1) {
                dup2(tab_pipefd[i][1], STDOUT_FILENO);
            }
            // Ferme tous les descripteurs de pipes dans le processus enfant
            for (int j = 0; j < nb_seq - 1; j++) {
                close(tab_pipefd[j][0]);
                close(tab_pipefd[j][1]);
            }
            // Exécute la commande
            if (expanded_cmd[0] != NULL && strcmp(expanded_cmd[0], "jobs") == 0) {
                jobs();
                exit(EXIT_SUCCESS);
            } else {
                execvp(expanded_cmd[0], expanded_cmd);
                perror("Erreur lors de l'exécution de la commande");
                // Libération de la mémoire en cas d'échec de `execvp`
                for (size_t k = 0; expanded_cmd[k] != NULL; k++) {
                    free(expanded_cmd[k]);
                }
                free(expanded_cmd);
                exit(EXIT_FAILURE);
            }
        }
        // Libération de la mémoire allouée pour `expanded_cmd` dans le processus parent
        for (size_t k = 0; expanded_cmd[k] != NULL; k++) {
            free(expanded_cmd[k]);
        }
        free(expanded_cmd);
        // Ferme les pipes dans le processus parent
        if (i > 0) {
            close(tab_pipefd[i - 1][0]);
        }
        if (i < nb_seq - 1) {
            close(tab_pipefd[i][1]);
        }
    }
    // Si en avant-plan, on attend tous les processus enfants
    if (!cmd->bg) {
        for (int i = 0; i < nb_seq; i++) {
            wait(NULL);
        }
    }
}

void execute_command(struct cmdline *cmd) {
    if (cmd == NULL || cmd->seq[0] == NULL) {
        return;
    }
    int nb_seq = 0;
    while (cmd->seq[nb_seq] != NULL) {
        nb_seq++;
    }
    if (nb_seq > 1) {
        execute_pipe_command_multiple(nb_seq,cmd);
    } else {
        // Une seule commande
        if (cmd->seq[0][0] != NULL && strcmp(cmd->seq[0][0], "jobs") == 0) {
            jobs();
            return;
        }
        char **expanded_cmd = expand_cmd(cmd->seq[0]);
        if (expanded_cmd == NULL) {
            fprintf(stderr, "Erreur lors de l'expansion de la commande.\n");
            return;
        }

        pid_t pid = fork();

        if (pid == -1) {
            perror("Erreur lors de la création du processus");
            exit(EXIT_FAILURE);

        } else if (pid == 0) {
            // Processus enfant

            // Gestion des redirections
            if (apply_redirections(cmd) == -1) {
                exit(EXIT_FAILURE);
            }

            execvp(expanded_cmd[0], expanded_cmd);
            perror("Erreur lors de l'exécution de la commande");
            exit(EXIT_FAILURE);
        } else {
            // Processus parent

            // Libération de la mémoire allouée par expand_cmd
            for (size_t k = 0; expanded_cmd[k] != NULL; k++) {
                free(expanded_cmd[k]);
            }
            free(expanded_cmd);

            if (cmd->bg == 0) {
                waitpid(pid, NULL, 0);
            } else {
                printf("Commande en arrière-plan\n");
                add_job(pid, cmd->seq[0][0], &liste_proc_back);
            }
        }
    }
}

void print_seq(struct cmdline *cmd) {
	//DEBUGGAGE
    if (cmd == NULL || cmd->seq == NULL) {
        printf("Aucune commande à afficher.\n");
        return;
    }

    printf("Contenu de seq:\n");
    for (int i = 0; cmd->seq[i] != NULL; i++) { // Parcourir chaque commande
        printf("Commande %d: ", i);
        for (int j = 0; cmd->seq[i][j] != NULL; j++) { // Parcourir chaque argument de la commande
            printf("'%s' ", cmd->seq[i][j]);
        }
        printf("\n");
    }
}

int main() {
        printf("Variante %d: %s\n", VARIANTE, VARIANTE_STRING);

#if USE_GUILE == 1
        scm_init_guile();
        /* register "executer" function in scheme */
        scm_c_define_gsubr("executer", 1, 0, 0, executer_wrapper);
#endif

	while (1) {
		struct cmdline *l;
		char *line=0;
		int i, j;
		char *prompt = "ensishell>";

		/* Readline use some internal memory structure that
		   can not be cleaned at the end of the program. Thus
		   one memory leak per command seems unavoidable yet */
		line = readline(prompt);
		if (line == 0 || ! strncmp(line,"exit", 4)) {
			terminate(line);
		}
		

#if USE_GNU_READLINE == 1
		add_history(line);
#endif


#if USE_GUILE == 1
		/* The line is a scheme command */
		if (line[0] == '(') {
			char catchligne[strlen(line) + 256];
			sprintf(catchligne, "(catch #t (lambda () %s) (lambda (key . parameters) (display \"mauvaise expression/bug en scheme\n\")))", line);
			scm_eval_string(scm_from_locale_string(catchligne));
			free(line);
                        continue;
                }
#endif

		/* parsecmd free line and set it up to 0 */
		l = parsecmd( & line); //l de type structline
		

		/* If input stream closed, normal termination */
		if (!l) {
		  
			terminate(0);
		}
		

		
		if (l->err) {
			/* Syntax error, read another command */
			printf("error: %s\n", l->err);
			continue;
		}

		if (l->in) printf("in: %s\n", l->in);
		if (l->out) printf("out: %s\n", l->out);
		if (l->bg) printf("background (&)\n");


		execute_command(l);
		
	}

}
