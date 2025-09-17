#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

int NUM_THREADS=10;
int compteur=0;
pthread_mutex_t m=PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t c=PTHREAD_COND_INITIALIZER;

void incremente(){
    compteur+=1;
    if(compteur==10)
    {
    pthread_cond_signal(&c);
    }
}
void wait(){
    if(compteur<10){
        pthread_cond_wait(&c,&m);
    }
}
void * hello_world(void* i){
    printf("hello_world thread numero %d identif %ld  \n",(*(int*)i),pthread_self());
    free(i);
    return NULL;
}
void * affiche_done(){
    wait();
    printf("done..  \n");
    return NULL;
}

int main(){
pthread_t tab_pid[11];
for (int i=0;i<10;i++){
    int* arg=malloc(sizeof(int));
    *arg=i;
    pthread_create(tab_pid+i,NULL,hello_world,(void*)arg);
    printf("thread %d created.\n",i);
}
int a=11;
pthread_create(tab_pid+10,NULL,affiche_done,(void*)&a);
for (int i=0;i<11;i++){
    pthread_join(tab_pid[i],NULL);
    incremente();
    printf("thread %d finished.\n",i);
}
printf("All threads finished.\n");

}