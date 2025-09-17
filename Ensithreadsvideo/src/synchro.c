#include "ensitheora.h"
#include "synchro.h"
#include <semaphore.h>
#include <pthread.h>
/* les variables pour la synchro, ici */
sem_t sem_taille_fenetre;   
sem_t sem_fenetre_prete;  
pthread_mutex_t mutex_buffer; 
pthread_cond_t cond_non_vide;  
pthread_cond_t cond_non_plein; 
pthread_mutex_t mutex_compteur; 
int count;
pthread_mutex_t mutex_hash; 
pthread_t pid_draw;

/* l'implantation des fonctions de synchro ici */
void init_semaphore()
{
    sem_init(&sem_fenetre_prete,0,0);
    sem_init(&sem_taille_fenetre,0,0);
}

void init_moniteur() {
    if (pthread_mutex_init(&mutex_buffer, NULL) != 0) {
        perror("Erreur d'initialisation du mutex");
        exit(EXIT_FAILURE); 
    }
    if (pthread_cond_init(&cond_non_vide, NULL) != 0) {
        perror("Erreur d'initialisation de la condition cond_non_vide");
        exit(EXIT_FAILURE);
    }
    if (pthread_cond_init(&cond_non_plein, NULL) != 0) {
        perror("Erreur d'initialisation de la condition cond_non_plein");
        exit(EXIT_FAILURE); 
    }
    if (pthread_mutex_init(&mutex_compteur, NULL) != 0) {
        perror("Erreur d'initialisation du mutex");
        exit(EXIT_FAILURE); 
    }
}
void envoiTailleFenetre(th_ycbcr_buffer buffer) {
windowsx=buffer[0].width;
windowsy=buffer[0].height;
sem_post(&sem_taille_fenetre);
}

void attendreTailleFenetre() {
sem_wait(&sem_taille_fenetre);
}

void signalerFenetreEtTexturePrete() 
{
    sem_post(&sem_fenetre_prete);
}

void attendreFenetreTexture() {
    sem_wait(&sem_fenetre_prete);
}

void debutConsommerTexture() 
{
pthread_mutex_lock(&mutex_compteur);
while(count==0)
{
 pthread_cond_wait(&cond_non_vide,&mutex_compteur);

}
pthread_mutex_unlock(&mutex_compteur);

}

void finConsommerTexture() 
{
pthread_mutex_lock(&mutex_compteur);
count--;
pthread_cond_signal(&cond_non_plein);
pthread_mutex_unlock(&mutex_compteur);
}

void debutDeposerTexture() 
{
pthread_mutex_lock(&mutex_compteur);
while(count==NBTEX)
{
 pthread_cond_wait(&cond_non_plein,&mutex_compteur);

}
pthread_mutex_unlock(&mutex_compteur);


}

void finDeposerTexture() 
{
pthread_mutex_lock(&mutex_compteur);
count++;
pthread_cond_signal(&cond_non_vide);
pthread_mutex_unlock(&mutex_compteur);
}

void cleanup_moniteur() {
    if (pthread_mutex_destroy(&mutex_buffer) != 0) {
        perror("Erreur de destruction du mutex");
    }
    if (pthread_cond_destroy(&cond_non_vide) != 0) {
        perror("Erreur de destruction de la condition cond_non_vide");
    }
    if (pthread_cond_destroy(&cond_non_plein) != 0) {
        perror("Erreur de destruction de la condition cond_non_plein");
    }
    if (pthread_mutex_destroy(&mutex_compteur) != 0) {
        perror("Erreur de destruction de la condition cond_non_plein");
    }
}
void cleanup_semaphore() {
    if (sem_destroy(&sem_taille_fenetre) != 0) {
        perror("Erreur de destruction du sémaphore sem_taille_fenetre");
    }
    if (sem_destroy(&sem_fenetre_prete) != 0) {
        perror("Erreur de destruction du sémaphore sem_fenetre_prete");
    }
}
