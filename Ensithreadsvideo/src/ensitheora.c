#include "ensitheora.h"
#include "stream_common.h"
#include "synchro.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdbool.h>
#include "synchro.h"
int windowsx = 0;
int windowsy = 0;
int tex_iaff = 0;
int tex_iwri = 0;
static SDL_Window *screen = NULL;
static SDL_Renderer *renderer = NULL;
struct TextureDate texturedate[NBTEX] = {};
SDL_Rect rect = {};
struct streamstate *theorastrstate = NULL;
void *draw2SDL(void *arg) {
  int serial = (int)(long long int)arg;
  struct streamstate *s = NULL;
  SDL_Texture *texture = NULL;
  //Cette fonction (à implémenter dans synchro.c) attend que le thread de décodage vidéo fournisse la taille de la fenêtre (windowsx et windowsy).
  attendreTailleFenetre();
  // create SDL window (if not done) and renderer
  //Crée une fenêtre SDL de taille windowsx x windowsy. Crée un moteur de rendu (renderer) associé à cette fenêtre.
  screen = SDL_CreateWindow("Ensimag lecteur ogg/theora/vorbis",
                            SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                            windowsx, windowsy, 0);
  renderer = SDL_CreateRenderer(screen, -1, 0);
  assert(screen);
  assert(renderer);
  // affichage en noir
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderClear(renderer);
  SDL_RenderPresent(renderer);
  // la texture
  texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_YV12,
                              SDL_TEXTUREACCESS_STREAMING, windowsx, windowsy);

  assert(texture);
  // remplir les planes de TextureDate
  for (int i = 0; i < NBTEX; i++) {
    texturedate[i].plane[0] = malloc(windowsx * windowsy);
    texturedate[i].plane[1] = malloc(windowsx * windowsy);
    texturedate[i].plane[2] = malloc(windowsx * windowsy);
  }
 //Notifie le thread de décodage vidéo que la fenêtre et les textures sont prêtes pour recevoir des frames.
  signalerFenetreEtTexturePrete();

  // ADD Your code HERE
  pthread_mutex_lock(&mutex_hash);
  //Récupère l'état du flux vidéo associé à l'identifiant serial dans la table theorastrstate.
  HASH_FIND_INT(theorastrstate, &serial, s);
  pthread_mutex_unlock(&mutex_hash);
  // END of your modification HERE

  assert(s->strtype == TYPE_THEORA);

  while (!fini) {
    // récupérer les évenements de fin
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      // handle your event here
      if (event.type == SDL_QUIT) {
        fini = true;
        break;
      }
    }
    //Indique que le thread d'affichage commence à consommer une texture du tampon.
    debutConsommerTexture();
    //Met à jour la texture SDL avec les données YUV de la frame actuellement affichée (tex_iaff).
    SDL_UpdateYUVTexture(texture, &rect, texturedate[tex_iaff].plane[0],
                         windowsx, texturedate[tex_iaff].plane[1], windowsx,
                         texturedate[tex_iaff].plane[2], windowsx);

    // Copy the texture with the renderer
    SDL_SetRenderDrawColor(renderer, 0, 0, 128, 255);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);

    double timemsfromstart = msFromStart();
    int delaims = (int)(texturedate[tex_iaff].timems - timemsfromstart);
    tex_iaff = (tex_iaff + 1) % NBTEX;

    finConsommerTexture();
    if (delaims > 0.0)
      SDL_Delay(delaims);
  }
  return 0;
}
void theora2SDL(struct streamstate *s) {
  assert(s->strtype == TYPE_THEORA);
  ogg_int64_t granulpos = -1;
  double framedate; // framedate in seconds
  th_ycbcr_buffer videobuffer;
  int res = th_decode_packetin(s->th_dec.ctx, &s->packet, &granulpos);
  framedate = th_granule_time(s->th_dec.ctx, granulpos);
  if (res == TH_DUPFRAME) // 0 byte duplicated frame
    return;

  assert(res == 0);
  // th_ycbcr_buffer buffer = {};
  static bool once = false;
  if (!once) {
    res = th_decode_ycbcr_out(s->th_dec.ctx, videobuffer);
    // Envoyer la taille de la fenêtre
    envoiTailleFenetre(videobuffer);
    attendreFenetreTexture();
    // copy the buffer
    rect.w = videobuffer[0].width;
    rect.h = videobuffer[0].height;
    // once = true;
  }

  // 1 seul producteur/un seul conso => synchro sur le nb seulement
  
  debutDeposerTexture();

  if (!once) {
    // for(unsigned int i = 0; i < 3; ++i)
    //    texturedate[tex_iwri].buffer[i] = buffer[i];
    once = true;
  } else
    res = th_decode_ycbcr_out(s->th_dec.ctx, videobuffer);

  // copy data in the current texturedate
  for (int pl = 0; pl < 3; pl++) {
    for (int i = 0; i < videobuffer[pl].height; i++) {
      memmove(texturedate[tex_iwri].plane[pl] + i * windowsx,
              videobuffer[pl].data + i * videobuffer[pl].stride,
              videobuffer[pl].width);
    }
  }
  texturedate[tex_iwri].timems = framedate * 1000;
  assert(res == 0);
  tex_iwri = (tex_iwri + 1) % NBTEX;

  finDeposerTexture();
  
  
}
