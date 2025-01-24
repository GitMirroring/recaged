/*
 * ReCaged - a Free Software, Futuristic, Racing Game
 *
 * Copyright (C) 2009, 2010, 2011, 2012, 2015, 2025 Mats Wahlberg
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

#ifndef _ReCaged_PROFILE_H
#define _ReCaged_PROFILE_H

#include "SDL_keyboard.h"

#include "simulation/joint.hpp"
#include "car.hpp"

//profile: stores the user's settings (including key list)
struct Profile {
	//the car the user is controlling
	class Car *car;

	//settings (loaded from conf)
	dReal digital_steer_speed[2], digital_throttle_speed[2];
	dReal digital_steer_center_speed[2], digital_throttle_center_speed[2];
	dReal analog_steer_speed, analog_throttle_speed;

	//keep track of last input type (to decide centering speed on no input)
	bool analog_steer, analog_throttle;

	//default camera number
	int camera_default;

	//player inputs
	struct {
		//states
		bool key_state, button_state;
		dReal axis_state;

		//mappings:

		//keyboard:
		SDL_Scancode key;

		//controller:
		SDL_GameControllerAxis axis;
		Sint16 axis_min, axis_max;

		SDL_GameControllerButton button;
	} input[9];

	//for list
	Profile *prev,*next;
};

extern Profile *profile_head;

const Profile profile_defaults = {
	NULL, //car
	//steering throttling speed
	{0.0001, 0.004}, {0.0001, 0.004},
	{0.0040, 0.008}, {0.0040, 0.008},
	0.02, 0.02,
	false, false,
	//default camera setting
	3,
	//control+camera selection keys
	{ //set states to false/0, set default inputs. Override in keys.lst
	{false, false, 0.0,	SDL_SCANCODE_UP,	SDL_CONTROLLER_AXIS_TRIGGERRIGHT,500, 32000,	SDL_CONTROLLER_BUTTON_A}, //accelerate
	{false, false, 0.0,	SDL_SCANCODE_DOWN,	SDL_CONTROLLER_AXIS_TRIGGERLEFT,500, 32000,	SDL_CONTROLLER_BUTTON_Y}, //reverse
	{false, false, 0.0,	SDL_SCANCODE_RIGHT,	SDL_CONTROLLER_AXIS_LEFTX,	500, 32000,	SDL_CONTROLLER_BUTTON_DPAD_RIGHT}, //right
	{false, false, 0.0,	SDL_SCANCODE_LEFT,	SDL_CONTROLLER_AXIS_LEFTX,	-500, -32000,	SDL_CONTROLLER_BUTTON_DPAD_LEFT}, //left
	{false, false, 0.0,	SDL_SCANCODE_SPACE,	SDL_CONTROLLER_AXIS_INVALID,	0, 0,		SDL_CONTROLLER_BUTTON_X}, //drift brakes
	{false, false, 0.0,	SDL_SCANCODE_F1,	SDL_CONTROLLER_AXIS_INVALID,	0, 0,		SDL_CONTROLLER_BUTTON_INVALID}, //cam1
	{false, false, 0.0,	SDL_SCANCODE_F2,	SDL_CONTROLLER_AXIS_INVALID,	0, 0,		SDL_CONTROLLER_BUTTON_INVALID}, //cam2
	{false, false, 0.0,	SDL_SCANCODE_F3,	SDL_CONTROLLER_AXIS_INVALID,	0, 0,		SDL_CONTROLLER_BUTTON_INVALID}, //cam3
	{false, false, 0.0,	SDL_SCANCODE_F4,	SDL_CONTROLLER_AXIS_INVALID,	0, 0,		SDL_CONTROLLER_BUTTON_INVALID}  //cam4
	}};


const struct Conf_Index profile_index[] = {
	{"digital:steer_speed",		'R' ,2 ,offsetof(Profile, digital_steer_speed)},
	{"digital:throttle_speed",	'R' ,2 ,offsetof(Profile, digital_throttle_speed)},
	{"digital:steer_center_speed",	'R' ,2 ,offsetof(Profile, digital_steer_center_speed)},
	{"digital:throttle_center_speed",'R',2 ,offsetof(Profile, digital_throttle_center_speed)},
	{"analog:steer_speed",		'R' ,1 ,offsetof(Profile, analog_steer_speed)},
	{"analog:throttle_speed",	'R' ,1 ,offsetof(Profile, analog_throttle_speed)},

	{"camera_default",   	   	'i' ,1 ,offsetof(Profile, camera_default)},

	{"",0,0}}; //end


//functions
Profile *Profile_Load(const char*);
void Profile_Remove(Profile*);
void Profile_Remove_All();
void Profile_Input_Collect(SDL_Event*);
void Profile_Input_Step(Uint32);

#endif
