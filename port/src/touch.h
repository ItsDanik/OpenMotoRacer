#ifndef TOUCH_H
#define TOUCH_H

#include <SDL.h>

/* The port's, Android: controls on the screen for a race. The buttons press the keys bound to
   the game's actions; the stick steers by degrees, as a joystick does. */

int touch_active(void);                 /* a race the player rides, with no dialog */
void touch_event(SDL_Renderer *ren, const SDL_Event *e);    /* the finger events */
void touch_frame(void);                 /* once a picture: lets go when no longer active */
void touch_release(void);
int touch_steer(void);                  /* the stick as a joystick's x: 0x8000 the middle */
void touch_draw(SDL_Renderer *ren);     /* over the picture, before it is shown */

#endif
