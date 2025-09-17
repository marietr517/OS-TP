#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

int NUM_THREADS=10;
struct moniteur {
    int* compt;
    pthread_mutex_t* mt;
    pthread_cond_t* ct;
};
void incremente(struct moniteur * m){
    pthread_mutex_lock(m->mt);
    *(m->compt)+=1;
    if(*(m->compt)==10)
    {
    pthread_cond_signal(m->ct);
    }
    pthread_mutex_unlock(m->mt);
}
void wait(struct moniteur * m){
    pthread_mutex_lock(m->mt);
    if(*(m->compt)<10){
        pthread_cond_wait(m->ct,m->mt);
    }
    pthread_mutex_unlock(m->mt);
}
void * hello_world(void* i){
    printf("hello_world thread numero %d identif %ld  \n",(*(int*)i),pthread_self());
    free(i);
    return NULL;
}
void * affiche_done(void * p){
    struct moniteur * m=(struct moniteur*)p;
    wait(m);
    printf("done..  \n");
    return NULL;
}

int main(){
pthread_t tab_pid[11];
pthread_mutex_t m=PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t c=PTHREAD_COND_INITIALIZER;
int compteur=0;
struct moniteur mo={&compteur,&m,&c};
for (int i=0;i<10;i++){
    /*attention_ici_ a l utilisation de i */
    int* arg=malloc(sizeof(int));
    *arg=i;
    pthread_create(tab_pid+i,NULL,hello_world,(void*)arg);
    printf("thread %d created.\n",i);
}
int a=11;
pthread_create(tab_pid+10,NULL,affiche_done,(void*)&mo);
for (int i=0;i<11;i++){
    pthread_join(tab_pid[i],NULL);
    incremente(&mo);
    printf("thread %d finished.\n",i);
}
printf("All threads finished.\n");

}

