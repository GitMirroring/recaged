/*
 * ReCaged - a Free Software, Futuristic, Racing Game
 *
 * Copyright (C) 2009, 2010, 2011, 2015, 2024 Mats Wahlberg
 *
 * This file is part of ReCaged.
 *
 * ReCaged is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * ReCaged is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with ReCaged.  If not, see <http://www.gnu.org/licenses/>.
 */ 

#include <SDL.h>
#include "threads.hpp"

//global Thread variables, will be more dynamic in future
Thread interface_thread = thread_defaults;
Thread simulation_thread = thread_defaults;


//simple way of making an atomic state for thread control:
static runlevel_type Runlevel=runlevel_done;
static SDL_mutex *runlevel_mutex;
void Set_Runlevel(runlevel_type runlevel) {
	SDL_mutexP(runlevel_mutex);
	Runlevel=runlevel;
	SDL_mutexV(runlevel_mutex);
}
runlevel_type Get_Runlevel() {
	SDL_mutexP(runlevel_mutex);
	runlevel_type runlevel=Runlevel;
	SDL_mutexV(runlevel_mutex);
	return runlevel;
}




Uint32 starttime = 0;
Uint32 racetime = 0;
void Threads_Launch(void)
{
	//start
	Log_Add (0, "Launching Threads (and race)");

	//for runlevel access
	runlevel_mutex = SDL_CreateMutex();

	//create mutex for ode locking
	simulation_thread.ode_mutex = SDL_CreateMutex();

	//and for signaling new render
	simulation_thread.sync_mutex = SDL_CreateMutex();
	simulation_thread.sync_cond = SDL_CreateCond();

	//prevent (unlikely) update/render collision
	simulation_thread.render_list_mutex = SDL_CreateMutex();

	starttime = SDL_GetTicks(); //how long it took for race to start

	//launch threads
	SDL_Thread *simulation = SDL_CreateThread (Simulation_Loop, "Simulation thread", NULL);
	Interface_Loop(); //we already got opengl context in main thread

	//wait for threads
	SDL_WaitThread (simulation, NULL);
	racetime = SDL_GetTicks() - starttime;

	//cleanup
	SDL_DestroyMutex(simulation_thread.ode_mutex);
	SDL_DestroyMutex(simulation_thread.sync_mutex);
	SDL_DestroyCond(simulation_thread.sync_cond);
	SDL_DestroyMutex(simulation_thread.render_list_mutex);
	SDL_DestroyMutex(runlevel_mutex);

	//done!
	Log_Add(0, "Threads (and race) Finished");
}

