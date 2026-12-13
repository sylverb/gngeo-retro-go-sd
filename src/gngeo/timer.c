/*  gngeo a neogeo emulator
 *  Copyright (C) 2001 Peponas Mathieu
 * 
 *  This program is free software; you can redistribute it and/or modify  
 *  it under the terms of the GNU General Public License as published by   
 *  the Free Software Foundation; either version 2 of the License, or    
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Library General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA. 
 */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <stdlib.h>
#include "emu.h"
#include "timer.h"
#include "state.h"
#include "ym2610/ym2610.h"
#include "neo_timing.h"
#ifdef GP2X
#include "ym2610-940/940shared.h"
#endif

double timer_count;
//Uint32 timer_count;

timer_struct *timer_list;
#define MAX_TIMER 3
timer_struct timers[MAX_TIMER];
extern int nb_interlace;
//int nb_timer=0;

/* A timer that expires is noticed at the next slice boundary, but the chip
 * reloads its counter at the exact expiry: a timer started from inside an
 * expiry callback (the YM2610 reloading its counter) counts from the
 * expiry time, not from the slice. Counting from the slice rounded every
 * period up to whole slices: a game's music tempo ran 3-4% slow, and a
 * looped sample restarted ~120 ms after it ended (nitd). */
static int in_expiry;
static double expiry_time;

double timer_get_time(void) {
//Uint32 timer_get_time(void) {
    return timer_count;
}

timer_struct *insert_timer(double duration, int param, void (*func) (int))
//timer_struct *insert_timer(Uint32 duration, int param, void (*func) (int))
{
    int i;
    for (i = 0; i < MAX_TIMER; i++) {
	if (timers[i].del_it) {
	    timers[i].time = (in_expiry ? expiry_time : timer_count) + duration;
	    timers[i].param = param;
	    timers[i].func = func;
	    //printf("Insert_timer %d duration=%f param=%d\n",i,duration,timers[i].param);
	    timers[i].del_it = 0;
	    return &timers[i];
	}
    }
    printf("YM2610: No timer free!\n");
    return NULL;		/* No timer free */
}

void free_all_timer(void) {
    int i;
    for (i = 0; i < MAX_TIMER; i++) {
	timers[i].del_it=1;
    }
}

#ifdef ENABLE_940T
void timer_callback_2610(int param){}
#else
void timer_callback_2610(int param);
#endif

void del_timer(timer_struct * ts)
{
    ts->del_it = 1;
}

static double inc;
//static Uint32 inc;

void my_timer(void)
{
    static int init = 1;
    int i;

    if (init) {
	//timer_init_save_state();
	init = 0;

	/* the YM2610 timers count real time: one frame is NEO_FRAME_SECONDS.
	 * The slots are freed by FMTimerInit when the sound chip starts; they
	 * are not freed here: a sound driver can start a timer before this
	 * first tick (mslug3 does at once), and freeing it here lost it for
	 * good -- the chip saw it running and never started it again. */
	inc = NEO_FRAME_SECONDS / nb_interlace;
    }

    timer_count += inc;

    for (i = 0; i < MAX_TIMER; i++) {
	if (timer_count >= timers[i].time && timers[i].del_it == 0) {
	    //printf("Timer_expire %d duration=%f param=%d\n",i,timers[i].time,timers[i].param);
	    in_expiry = 1;
	    expiry_time = timers[i].time;
	    if (timers[i].func) timers[i].func(timers[i].param);
	    in_expiry = 0;
	    timers[i].del_it = 1;
	}
    }
}
