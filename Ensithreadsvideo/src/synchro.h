#ifndef SYNCHRO_H
#define SYNCHRO_H

#include "ensitheora.h"
#include <stdbool.h>
#include <semaphore.h>
#include <pthread.h>
extern bool fini;

/* Les extern des variables pour la synchro ici */
extern sem_t sem_taille_fenetre;      
extern sem_t sem_fenetre_prete;       
extern pthread_mutex_t mutex_buffer;  
extern pthread_cond_t cond_non_vide;  
extern pthread_cond_t cond_non_plein; 
extern int count;   
extern pthread_mutex_t mutex_hash; 
extern pthread_t pid_draw;   
/* Fonctions de synchro à implanter */
void envoiTailleFenetre(th_ycbcr_buffer buffer);
void attendreTailleFenetre();
void attendreFenetreTexture();
void signalerFenetreEtTexturePrete();
void debutConsommerTexture();
void finConsommerTexture();
void debutDeposerTexture();
void finDeposerTexture();
void init_semaphore();
void init_moniteur();
void cleanup_moniteur();
void cleanup_semaphore() ;
#endif
