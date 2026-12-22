// Le espressioni di BIT: solo numeri, il motore li raggiunge con una molla.
// Stessi valori del simulatore (campi nell'ordine di Pose).
#include "face.h"

const Expr EXPR[NEXPR] = {
  // quando è a riposo
  {"Normale", {60.0f, 80.0f, 60.0f, 80.0f, .0f, .0f, .0f, .0f, .0f, 1.0f, .0f, .0f, .0f, .0f, 32.0f, .5f, .0f, .35f, .0f, .0f, .0f},
   K_EYE, K_EYE, rgb(0x8f7bff)},
  // ogni tanto, e quando ti saluta
  {"Felice", {60.0f, 80.0f, 60.0f, 80.0f, .0f, .0f, .0f, .42f, .42f, 1.0f, .0f, .0f, .0f, .0f, 56.0f, 1.0f, .55f, 1.0f, .0f, .0f, .0f},
   K_EYE, K_EYE, rgb(0xffcc2e)},
  // ogni tanto, da solo
  {"Occhiolino", {60.0f, 80.0f, 60.0f, 80.0f, .0f, .0f, .0f, .0f, .0f, 1.0f, .0f, -4.0f, .0f, .0f, 44.0f, .95f, .0f, .9f, .08f, .0f, .0f},
   K_EYE, K_ARC_UP, rgb(0x3ddbb0)},
  // se lo accarezzi
  {"Innamorato", {74.0f, 70.0f, 74.0f, 70.0f, .0f, .0f, .0f, .0f, .0f, 1.0f, .0f, .0f, .0f, .0f, 40.0f, 1.0f, .4f, 1.0f, .0f, .0f, .0f},
   K_HEART, K_HEART, rgb(0xff8fbc)},
  // se lo accarezzi a lungo
  {"Timido", {50.0f, 64.0f, 50.0f, 64.0f, .1f, .1f, .0f, .0f, .0f, 1.0f, .0f, .0f, .0f, .0f, 18.0f, .55f, .0f, 1.6f, .06f, .75f, .7f},
   K_EYE, K_EYE, rgb(0xffb59c)},
  // al primo tocco
  {"Sorpreso", {70.0f, 94.0f, 70.0f, 94.0f, .0f, .0f, .0f, .0f, .0f, .62f, 1.0f, -10.0f, -.12f, -10.0f, 26.0f, .0f, 1.0f, .0f, .0f, .0f, .0f},
   K_EYE, K_EYE, rgb(0x4cc3ff)},
  // ogni tanto, da solo
  {"Sospettoso", {60.0f, 80.0f, 60.0f, 80.0f, .42f, .24f, .0f, .14f, .1f, 1.0f, 1.0f, 12.0f, .05f, -10.0f, 34.0f, -.15f, .0f, .0f, -.05f, .0f, .0f},
   K_EYE, K_EYE, rgb(0xc9db45)},
  // dopo 4 tocchi di fila
  {"Arrabbiato", {60.0f, 80.0f, 60.0f, 80.0f, .3f, .3f, .36f, .0f, .0f, 1.0f, 1.0f, 16.0f, .4f, 16.0f, 42.0f, -.85f, .0f, .0f, .0f, .0f, .0f},
   K_EYE, K_EYE, rgb(0xff5342)},
  // se perdi un follower
  {"Triste", {60.0f, 80.0f, 60.0f, 80.0f, .24f, .24f, -.32f, .0f, .0f, 1.0f, 1.0f, 2.0f, -.38f, 2.0f, 34.0f, -.9f, .0f, .0f, .0f, .0f, .35f},
   K_EYE, K_EYE, rgb(0x5b93f2)},
  // di notte, o dopo 10 minuti da solo
  {"Addormentato", {60.0f, 80.0f, 60.0f, 80.0f, .0f, .0f, .0f, .0f, .0f, 1.0f, .0f, .0f, .0f, .0f, 14.0f, .0f, .28f, .5f, .05f, .0f, .0f},
   K_ARC_DOWN, K_ARC_DOWN, rgb(0x7f86ff)},
  // mentre lavori
  {"Concentrato", {60.0f, 70.0f, 60.0f, 70.0f, .2f, .2f, .0f, .1f, .1f, 1.0f, .0f, .0f, .0f, .0f, 22.0f, .1f, .0f, .0f, .0f, .0f, .0f},
   K_EYE, K_EYE, rgb(0xf4efe4)},
  // ogni tanto, a 72 BPM
  {"In musica", {60.0f, 80.0f, 60.0f, 80.0f, .0f, .0f, .0f, .0f, .0f, 1.0f, .0f, .0f, .0f, .0f, 42.0f, .95f, .0f, 1.0f, .0f, .0f, .0f},
   K_ARC_UP, K_ARC_UP, rgb(0xc65bff)},
  // ogni 50 minuti di lavoro
  {"Pausa caffè", {60.0f, 80.0f, 60.0f, 80.0f, .0f, .0f, .0f, .0f, .0f, 1.0f, .0f, .0f, .0f, .0f, 30.0f, .7f, .0f, .6f, .0f, .0f, .25f},
   K_EYE, K_EYE, rgb(0xe0a467)},
  // dopo 7 tocchi di fila
  {"Stordito", {78.0f, 78.0f, 78.0f, 78.0f, .0f, .0f, .0f, .0f, .0f, 1.0f, .0f, .0f, .0f, .0f, 52.0f, .0f, .0f, .0f, .0f, .0f, .0f},
   K_SPIRAL, K_SPIRAL, rgb(0xa5e04f)},
  // quando arriva un follower
  {"Festa", {80.0f, 80.0f, 80.0f, 80.0f, .0f, .0f, .0f, .0f, .0f, 1.0f, .0f, .0f, .0f, .0f, 62.0f, 1.0f, .8f, 1.0f, .0f, .0f, .0f},
   K_STAR, K_STAR, rgb(0xff8a2b)},
};
