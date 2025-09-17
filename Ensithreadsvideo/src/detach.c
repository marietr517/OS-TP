/*la partie bonus avec detach*/

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

int NUM_THREADS = 10;

struct moniteur {
    int* compt;
    pthread_mutex_t* mt;
    pthread_cond_t* ct;
};

// Fonction pour incrémenter le compteur
void incremente(struct moniteur* m) {
    pthread_mutex_lock(m->mt);
    *(m->compt) += 1;
    if (*(m->compt) == 10) {
        pthread_cond_signal(m->ct);
    }
    pthread_mutex_unlock(m->mt);
}

// Fonction pour attendre que le compteur atteigne 10
void wait(struct moniteur* m) {
    pthread_mutex_lock(m->mt);
    while (*(m->compt) < 10) {
        pthread_cond_wait(m->ct, m->mt);
    }
    pthread_mutex_unlock(m->mt);
}

// Thread pour afficher "hello_world"
void* hello_world(void* i) {
    int id = *(int*)i;
    struct moniteur* m = (struct moniteur*)(((int**)i)[1]);
    free(i); // Libérer la mémoire du numéro de thread
    printf("hello_world thread numero %d identif %ld\n", id, pthread_self());
    incremente(m); // Signaler l'incrémentation au moniteur
    return NULL;
}

// Thread pour afficher "done"
void* affiche_done(void* p) {
    struct moniteur* m = (struct moniteur*)p;
    wait(m);
    printf("done..\n");
    return NULL;
}

int main() {
    pthread_t tab_pid[11];
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t c = PTHREAD_COND_INITIALIZER;
    int compteur = 0;
    struct moniteur mo = {&compteur, &m, &c};

    // Créer les threads "hello_world" et les détacher
    for (int i = 0; i < NUM_THREADS; i++) {
        int* arg = malloc(2 * sizeof(void*));
        arg[0] = i;                     // Numéro de thread
        ((void**)arg)[1] = &mo;         // Pointeur vers le moniteur
        if (pthread_create(&tab_pid[i], NULL, hello_world, (void*)arg) != 0) {
            perror("Error creating thread");
            return 1;
        }
        pthread_detach(tab_pid[i]); // Détacher le thread "hello"
        printf("thread %d created and detached.\n", i);
    }

    // Créer le thread "done"
    if (pthread_create(&tab_pid[10], NULL, affiche_done, (void*)&mo) != 0) {
        perror("Error creating thread");
        return 1;
    }

    // Attendre la fin du thread "done"
    if (pthread_join(tab_pid[10], NULL) != 0) {
        perror("Error joining thread");
        return 1;
    }

    printf("All threads finished.\n");
    return 0;
}
