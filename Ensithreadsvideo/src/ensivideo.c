#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include "oggstream.h"
#include "stream_common.h"
#include "synchro.h"
int main(int argc, char *argv[]) {
  int res;

  if (argc != 2) {
    fprintf(stderr, "Usage: %s FILE", argv[0]);
    exit(EXIT_FAILURE);
  }
  assert(argc == 2);

  // Initialisation de la SDL
  res = SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS);
  atexit(SDL_Quit);
  assert(res == 0);

  // Your code HERE
  // start the two stream readers (theoraStreamReader and vorbisStreamReader)
  // each in a thread
  void * status;
  pthread_t pid_theora, pid_vorbis;
  pthread_create(&pid_theora,NULL,theoraStreamReader,(void *)argv[1]);
  pthread_create(&pid_vorbis,NULL,vorbisStreamReader,(void *)argv[1]);
  init_semaphore();
  init_moniteur();
  // wait for vorbis thread
  pthread_join(pid_vorbis,&status);
  
  // 1 seconde of sound in advance, thus wait 1 seconde
  // before leaving
  sleep(1);
  pthread_cancel(pid_theora);
  pthread_cancel(pid_draw);
  // Wait for theora and theora2sdl threads
  pthread_join(pid_theora,&status);
  pthread_join(pid_draw,&status);
  // TODO
  /* liberer des choses ? */
  /*on libère quoi????*/
  cleanup_semaphore();
  cleanup_moniteur();
  exit(EXIT_SUCCESS);
}
