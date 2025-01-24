/*
 * ReCaged - a Free Software, Futuristic, Racing Game
 *
 * Copyright (C) 2009, 2010, 2011, 2012, 2014, 2015, 2024 Mats Wahlberg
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

//Autoconf results and settings
#include <config.h>

#include <SDL.h>
#include <SDL_messagebox.h>
#include <GL/glew.h>

#include "common/internal.hpp"
#include "assets/track.hpp"
#include "assets/profile.hpp"
#include "common/threads.hpp"
#include "common/log.hpp"
#include "common/directories.hpp"

#include "assets/track.hpp"
#include "assets/profile.hpp"

#include "render_list.hpp"
#include "geom_render.hpp"

#include "assets/image.hpp"

static SDL_Window *window;
static SDL_GLContext context;
static Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
static const char title[]="ReCaged  " PACKAGE_VERSION "  \"" PACKAGE_CODENAME "\""; //window title

//exposed properties
static int drawable_w,drawable_h; //resolution (in pixels!) of window
bool drawable_msaa; //has msaa ready

//TMP: keep track of demo object creation stuff
Module *box = NULL;
Module *sphere = NULL;
Module *funbox = NULL;
Module *molecule = NULL;

//needed by graphics_buffers:
float view_angle_rate_x=0.0;
float view_angle_rate_y=0.0;
//

//remember if rendering background or not
static bool background = true;
//

//for vbo handling (for splash screen)
#define BUFFER_OFFSET(i) ((char *)NULL + (i))

static void Resize()
{
	//note: SDL_GL_GetDrawableSize() has been replaced by SDL_GetWindowSizeInPixels() in SDL3
	//and later versions of SDL2, but remains the reliable solution across all versions of SDL2.
	SDL_GL_GetDrawableSize(window, &drawable_w, &drawable_h);
	Log_Add(2, "Resizing to: %dx%d in pixels",drawable_w,drawable_h);

	glViewport (0,0,drawable_w,drawable_h);
	glMatrixMode (GL_PROJECTION);
	glLoadIdentity();

	//lets calculate FOV based on the player's _real_ perspective...
	//the player should specify an eye_distance in internal.conf
	float angle;

	if (internal.vfov) { //fixed vertical
		angle = ( (internal.vfov/2.0) * M_PI/180);
		view_angle_rate_y = tan(angle);
		view_angle_rate_x = view_angle_rate_y * ((GLfloat) drawable_w/drawable_h);

		//just for info below
		angle=atan(view_angle_rate_x);
	}
	else {
		if (internal.hfov) { //fixed horizontal
			angle = ( (internal.hfov/2.0) * M_PI/180);
		}
		else //dynamic
		{
			//angle between w/2 (distance from center of screen to right edge) and players eye distance
			angle = atan( (((GLfloat) drawable_w)/2.0)/internal.dist );
		}

		//useful for more things:
		//x = rate*depth
		view_angle_rate_x = tan(angle);
		//y = rate*depth (calculated from ratio of window resolution aspect)
		view_angle_rate_y = view_angle_rate_x * ((GLfloat) drawable_h/drawable_w);
		//
	}

	Log_Add(1, "Window resize: %dx%d, horizontal FOV: %f", drawable_w, drawable_h, 2*angle*180/M_PI);


	//x position at close clipping
	GLfloat x = track.clipping[0] * view_angle_rate_x;
	//y -''-
	GLfloat y = track.clipping[0] * view_angle_rate_y;

	//set values
	glFrustum(-x, x, -y, y, track.clipping[0], track.clipping[1]);

	//switch back to usual matrix
	glMatrixMode (GL_MODELVIEW);
	glLoadIdentity();
}


//simple rendering of image (splash screen) when loading
//TODO: make static (right now it is a "friend" of the Image_Texture class)
bool Splash(const char *file)
{
	Log_Add(2, "Using \"%s\" for splash screen", file);

	//load texture from file
	Image image;

	if (!image.Load(file))
		return false;

	//create texture and bind it
	Image_Texture *texture=image.Create_Texture();

	if (!texture)
		return false;

	glBindTexture(GL_TEXTURE_2D, texture->GetID());

	//create quad for rendering it
	GLfloat imageratio= (GLfloat)image.Width() / (GLfloat)image.Height();
	GLfloat screenratio = (GLfloat)drawable_w / (GLfloat)drawable_h;
	GLfloat x,y; //size of quad

	//wider than window, fill width (border above/below)
	if (imageratio > screenratio)
	{
		x=(GLfloat)drawable_w; //100%
		y=(x/imageratio); //=x*height/width
	}
	//narrower than window (fill height, borders on sides)
	else
	{
		y=(GLfloat)drawable_h;
		x=(y*imageratio);
	}

	//x and y gives us the bottom-right corner of the quad, if also got the
	//top-left corner. enter x0 and y0!
	GLfloat x0=((GLfloat)drawable_w-x)/2.0; //half of unused screen area (if any)
	GLfloat y0=((GLfloat)drawable_h-y)/2.0; //-''-

	//x, y, z, u, v components/channels
	GLfloat quad[]=
	{
		x0+x,	y0,	-1.0,	1.0,	0.0,
		x0,	y0,	-1.0,	0.0,	0.0,
		x0,	y0+y,	-1.0,	0.0,	1.0,
		x0+x,	y0+y,	-1.0,	1.0,	1.0,
	};

	//create vbo and upload above quad to it
	GLuint vbo;
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*4*5, quad, GL_STATIC_DRAW);
	glVertexPointer(3, GL_FLOAT, sizeof(GLfloat)*5, BUFFER_OFFSET(0));
	glTexCoordPointer(2, GL_FLOAT, sizeof(GLfloat)*5, BUFFER_OFFSET(sizeof(GLfloat)*3));

	//change projection matrix to ortho mode, store old matrix
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glOrtho(0, drawable_w, drawable_h, 0, 0, 10);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity(); //clear, just in case

	//arbitrary clear colour, but black background works for most people
	glClearColor (0.0, 0.0, 0.0, 1.0);
	glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//enable lots of stuff:
	glEnableClientState(GL_VERTEX_ARRAY); //coordinates
	glEnableClientState(GL_TEXTURE_COORD_ARRAY); //UVs

	glEnable(GL_TEXTURE_2D); //texture
	glEnable(GL_BLEND); //alpha blending (looks even better without a single background colour...)
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); //a common function, looks good

	//
	//and with all that done, it just remains to run the following, once.
	glDrawArrays(GL_QUADS, 0, 4); //ZOMG!
	SDL_GL_SwapWindow(window); //and show it to the user! :)
	//

	//and now start the clean up:
	glDisable(GL_TEXTURE_2D);
	glDisable(GL_BLEND);
	glDisableClientState(GL_VERTEX_ARRAY);
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);

	//delete vbo and texture
	glDeleteBuffers(1, &vbo);
	delete texture;

	//restore good old perspective matrix
	glMatrixMode (GL_PROJECTION);
	glPopMatrix();
	glMatrixMode (GL_MODELVIEW);

	return true;
}


void Interface_ShowError(const char *msg) {
	//SHOULD ONLY BE CALLED FROM MAIN THREAD! (TODO: remove threads...)
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error!", msg, window);
}

bool Interface_Init(bool windowed, bool fullscreen, int xres, int yres)
{
	Log_Add(0, "Initializing interface");

	/*
	troligtvis event filter??
	OM kms: kolla att /dev/input/event(???) kan öppnas! annars, save you from yourself.
	SDL_GetCurrentVideoDriver?

	för android och kms: sätt res x,y=0, och SDL_WINDOW_FULLSCREEN_DESKTOP

	gamepad hotplugging
	SDL_CONTROLLERDEVICEADDED, SDL_CONTROLLERDEVICEREMOVED, SDL_CONTROLLERDEVICEREMAPPED, or SDL_CONTROLLERSTEAMHANDLEUPDATED

	adaptive vsync
        SDL_GL_SetSwapInterval(...);
	*/

	//TODO: request specific GL/GLES and versions
	//configure what GL to request, BEFORE SDL_INIT_VIDEO! (for gl1.2, gl1.5: leave unspecified)
	//SDL_GL_ResetAttributes();
	//only set for ES1.1, ES3.X and GL3.3Core, keep unspecified GLLegacy (to get compatibility and highest)
	//SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
	//SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE); //in GL3.2 and later
	//SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 1);
	//SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);

	//initialize video
	if (SDL_InitSubSystem (SDL_INIT_VIDEO)) //automatically inits events subsys
	{
		Log_Add(-2, "Could not initialize video: %s", SDL_GetError());
		return false;
	}

	Log_Add(1, "SDL2 video initialized, driver: \"%s\"", SDL_GetCurrentVideoDriver());

	//TODO: check for "KMSDRM", "ANDROID"
	// - always force fullscreen
	// - for KMS: check if any /dev/input/(event?)* can be opened, otherwise protect the user

	if (SDL_InitSubSystem (SDL_INIT_GAMECONTROLLER)) //automatically inits joystick subsys
	{
		Log_Add(-2, "Could not initialize joystick support: %s", SDL_GetError());
		return false;
	}


	//configure properties before creating window
	SDL_GL_SetAttribute (SDL_GL_DOUBLEBUFFER, 1); //make sure double-buffering
	SDL_GL_SetAttribute (SDL_GL_DEPTH_SIZE, 16); //good default (Z buffer)
	SDL_GL_SetAttribute (SDL_GL_STENCIL_SIZE, 0); //not used yet
	if (internal.msaa)
	{
		SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
		SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, internal.msaa);
		drawable_msaa=true;
	}
	else {
		drawable_msaa=false;
	}

	//try to create window
	int x, y;
	if (!windowed && (fullscreen || internal.fullscreen)) //fullscreen (and not forcing window)
	{
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP; //add fullscreen flag
		//sdl2 will automatically set the right resolution!
		x = 0;
		y = 0;

		Log_Add(1, "Window creation (fullscreen), MSAA: %d", internal.msaa);
	}
	else //windowed mode
	{
		//set resolution from conf or as forced by args
		x= (xres > 0)? xres : internal.res[0];
		y= (yres > 0)? yres : internal.res[1];

		Log_Add(1, "Window creation: %dx%d, MSAA: %d", x, y, internal.msaa);
	}

	//try to set video

	//TODO: set icon (from embedded in the executable?)
	window = SDL_CreateWindow(title,
			SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, //x and y position
			x, y, //width and height
			flags);


	//failure
	if (!window)
	{
		if (drawable_msaa)
		{
			Log_Add(-1, "Could not request MSAA, will try again without. Error was: %s", SDL_GetError());
			SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 0);
			SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 0);
			drawable_msaa=false; //make sure rest of code knows it's disabled
			window = SDL_CreateWindow(title,
					SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, //x and y position
					x, y, //width and height
					flags);
		}

		//still no go?
		if (!window)
		{
			Log_Add(-2, "Could not create window: %s", SDL_GetError());
			return false;
		}
	}

	context = SDL_GL_CreateContext(window);
	if (!context)
	{
		Log_Add(-2, "Could not create GL context: %s", SDL_GetError());
		SDL_DestroyWindow(window);
		SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
		return false;
	}


	//check if graphics is good enough
	if (glewInit() != GLEW_OK)
	{
		Log_Add(-2, "Could not initialize GLEW");
		SDL_GL_DeleteContext(context);
		SDL_DestroyWindow(window);
		SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
		return false;
	}

	Log_Add(1, "GL context created, version: %s", glGetString(GL_VERSION));
	Log_Add(2, "Vendor: %s", glGetString(GL_VENDOR));
	Log_Add(2, "Renderer: %s", glGetString(GL_RENDERER));


	//need at least GL 1.1
	if (!GLEW_VERSION_1_1) {
		Log_Add(-2, "You do not have OpenGL 1.1. Your GL version is: \"%s\"", glGetString(GL_VERSION));
		SDL_GL_DeleteContext(context);
		SDL_DestroyWindow(window);
		SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
		return false;
	}

	//not 1.5, might still be possible to solve by extension
	if (!GLEW_VERSION_1_5)
	{
		if (GLEW_ARB_vertex_buffer_object) {
			Log_Add(1, "GL is below 1.5, but GL_ARB_vertex_buffer_object exists. Remapping functions");

			//GLEW does not support aliasing automatically, guess I'll have to do this myself
			glBindBuffer = glBindBufferARB;
			glBufferData = glBufferDataARB;
			glBufferSubData = glBufferSubDataARB;
			glDeleteBuffers = glDeleteBuffersARB;
			glGenBuffers = glGenBuffersARB;
			glGetBufferParameteriv = glGetBufferParameterivARB;
			glGetBufferPointerv = glGetBufferPointervARB;
			glGetBufferSubData = glGetBufferSubDataARB;
			glIsBuffer = glIsBufferARB;
			glMapBuffer = glMapBufferARB;
			glUnmapBuffer = glUnmapBufferARB;
		}
		else {
			//TODO
			Log_Add(-2, "You do not have OpenGL 1.5 (and no GL_ARB_vertex_buffer_object extension). Your GL version is: \"%s\"", glGetString(GL_VERSION));
			SDL_GL_DeleteContext(context);
			SDL_DestroyWindow(window);
			SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
			return false;
		}
	}

	//hide cursor
	SDL_ShowCursor (SDL_DISABLE);

	//set up window, as if resized
	Resize();

	//
	//options
	//

	//make sure everything is rendered with highest possible quality
	glHint(GL_FOG_HINT, GL_NICEST);
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);

	//this seems like a good place to configure lighting model:
	if (internal.separate_specular) //calculate specular lighting _without_ texture
		glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR);
	else
		glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SINGLE_COLOR);

	//and render splash screen, if found (not fatal if fails)
	Splash("recaged.png");

	//things possibly used in future:
	/*
	glHint(GL_GENERATE_MIPMAP_HINT, GL_NICEST);
	glHint(GL_FRAGMENT_SHADER_DERIVATIVE_HINT, GL_NICEST);
	glHint(GL_TEXTURE_COMPRESSION_HINT, GL_NICEST);
	*/

	//okay, ready:
	Set_Runlevel(runlevel_running);

	//everything ok
	return true;
}

int Interface_Loop ()
{
	Log_Add(1, "Starting interface loop");

	//just make sure not rendering geoms yet
	geom_render_level = 0;
	interface_thread.count=0;

	//store current time
	Uint32 time_old = SDL_GetTicks();

	//only stop render if done with race
	while (Get_Runlevel() != runlevel_done)
	{
		//make sure only render frame after it's been simulated
		//quckly lock mutex in order to listen to simulation broadcasts
		//(but only if there is no new frame already)
		if (internal.sync_interface && !Render_List_Updated())
		{
			SDL_mutexP(simulation_thread.sync_mutex);
			//if no signal in half a second, stop waiting
			SDL_CondWaitTimeout (simulation_thread.sync_cond, simulation_thread.sync_mutex, 500);
			SDL_mutexV(simulation_thread.sync_mutex);
		}

		//get time
		Uint32 time = SDL_GetTicks();
		//how much it differs from old
		Uint32 delta = time-time_old;
		time_old = time;
		//

		//current car
		Car *car = profile_head->car;

		//check all sdl events
		SDL_Event event;
		SDL_GameController *controller; //temporarily used for open/close
		while (SDL_PollEvent (&event))
		{
			switch (event.type)
			{
				case SDL_WINDOWEVENT:
					switch (event.window.event) {
						//TODO: also if moved to another window? (changed DPI)
						case SDL_WINDOWEVENT_SIZE_CHANGED: //covers all //cases
							//note: I am not sure the supplied data1
							//and data2 is in pixels (in case of
							//high-dpi), resolution is left to Resize()
							//to sort out properly
							Resize();
							break;

						//case SDL_WINDOWEVENT_LEAVE:
						case SDL_WINDOWEVENT_FOCUS_LOST:
						case SDL_WINDOWEVENT_HIDDEN:
							Log_Add(1, "(FIXME: pause when losing focus (or being iconified)!)");
							break;

						case SDL_WINDOWEVENT_CLOSE:
							Set_Runlevel(runlevel_done);
							break;

						default:
							//Log_Add(1, "Ignoring unhandled window event");
							break;
					}
				break;

				case SDL_QUIT:
					Set_Runlevel(runlevel_done);
				break;

				//check for special key presses (tmp debug/demo keys)
				case SDL_KEYDOWN:
					switch (event.key.keysym.scancode)
					{
						//escape always quits
						case SDL_SCANCODE_ESCAPE:
							Set_Runlevel(runlevel_done);
						break;

						//box creation
						case SDL_SCANCODE_F5:
							SDL_mutexP(simulation_thread.ode_mutex);
							box->Create (0,0,10);
							SDL_mutexV(simulation_thread.ode_mutex);
						break;

						//sphere creation
						case SDL_SCANCODE_F6:
							SDL_mutexP(simulation_thread.ode_mutex);
							sphere->Create (0,0,10);
							SDL_mutexV(simulation_thread.ode_mutex);
						break;

						//create funbox
						case SDL_SCANCODE_F7:
							SDL_mutexP(simulation_thread.ode_mutex);
							funbox->Create (0,0,10);
							SDL_mutexV(simulation_thread.ode_mutex);
						break;

						//molecule
						case SDL_SCANCODE_F8:
							SDL_mutexP(simulation_thread.ode_mutex);
							molecule->Create (0,0,10);
							SDL_mutexV(simulation_thread.ode_mutex);
						break;

						//switch car
						case SDL_SCANCODE_F9:
							//not null
							if (car)
							{
								//next in list
								car = car->next;
								//in case at end of list, go to head
								if (!car)
									car = Car::head;

								//set new car
								profile_head->car = car;
								default_camera.Set_Car(car);
							}
						break;

						//recreate car
						case SDL_SCANCODE_F10:
							if (car)
							{
								SDL_mutexP(simulation_thread.ode_mutex);
								car->Recreate(track.start[0], track.start[1], track.start[2]);
								SDL_mutexV(simulation_thread.ode_mutex);
							}
						break;

						//pause physics
						case SDL_SCANCODE_F11:
							if (Get_Runlevel() == runlevel_paused)
								Set_Runlevel(runlevel_running);
							else
								Set_Runlevel(runlevel_paused);
						break;

						//switch what to render
						case SDL_SCANCODE_F12:
							//increase geom rendering level, and reset if at last
							if (++geom_render_level >= 6)
								geom_render_level = 0;
						break;

						default:
							break;
					}
				break;

				case SDL_CONTROLLERDEVICEADDED:
					controller = SDL_GameControllerOpen(event.cdevice.which);
					if (controller == NULL)
						Log_Add(-1, "Unable to open new controller: %s", SDL_GetError());
					else
						Log_Add(1, "Opened new controller: %s", SDL_GameControllerName(controller));

					Log_Add(1, "Total number of controllers: %d", SDL_NumJoysticks());
				break;

				case SDL_CONTROLLERDEVICEREMOVED:
					//this may be unnecessary:
					controller = SDL_GameControllerFromInstanceID(event.cdevice.which);
					if (controller == NULL)
						Log_Add(-1, "Unable to identify controller to close: %s", SDL_GetError());
					else {
						Log_Add(1, "Closing controller: %s", SDL_GameControllerName(controller));
						SDL_GameControllerClose(controller);
					}

					Log_Add(1, "Total number of controllers: %d", SDL_NumJoysticks());
				break;

				//always quit with back/start buttons
				case SDL_CONTROLLERBUTTONDOWN:
					if (	event.cbutton.button == SDL_CONTROLLER_BUTTON_START ||
						event.cbutton.button == SDL_CONTROLLER_BUTTON_BACK  )
						Set_Runlevel(runlevel_done);
				break;

				default:
					break;
			}

			//make sure not performing anything else
			if (Get_Runlevel() == runlevel_done)
				break;

			//and always send this to profiles
			Profile_Input_Collect(&event);
		}

		//again, not performing anything else
		if (Get_Runlevel() == runlevel_done)
			break;

		//(tmp) camera movement keys:
		const Uint8 *keys = SDL_GetKeyboardState(NULL);

		if (keys[SDL_SCANCODE_D]) //+x
			default_camera.Move(+0.03*delta, 0, 0);
		if (keys[SDL_SCANCODE_A]) //-x
			default_camera.Move(-0.03*delta, 0, 0);

		if (keys[SDL_SCANCODE_W]) //+y
			default_camera.Move(0, +0.03*delta, 0);
		if (keys[SDL_SCANCODE_S]) //-y
			default_camera.Move(0, -0.03*delta, 0);

		if (keys[SDL_SCANCODE_Q]) //+z
			default_camera.Move(0, 0, +0.03*delta);
		if (keys[SDL_SCANCODE_E]) //-z
			default_camera.Move(0, 0, -0.03*delta);
		//

		//car control
		if (Get_Runlevel() ==runlevel_running)
			Profile_Input_Step(delta);


		//start rendering

		//check if now switching to geom rendering with no background...
		if (geom_render_level == 5 && background)
		{
			//black background
			glClearColor (0.0, 0.0, 0.0, 1.0);
			background = false;
		}
		//if now switching from geom rendering...
		else if (!background && geom_render_level != 5)
		{
			//restore track specified background
			glClearColor (track.background[0],track.background[1],track.background[2],1.0);
			background = true;
		}

		//clear screen
		glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		//check/set updated scene+camera
		Render_List_Prepare();

		//place sun
		glLightfv (GL_LIGHT0, GL_POSITION, track.position);

		//render models (if not 2 or more level of geom rendering)
		if (geom_render_level < 3)
			Render_List_Render();

		//render geoms (if nonzero level)
		if (geom_render_level)
			Geom_Render();

		//swap the 2 gl buffers
		SDL_GL_SwapWindow(window);

		//keep track of how many rendered frames
		++interface_thread.count;
	}

	//during rendering, memory might be allocated
	//(will quickly be reallocated in each race and can be removed)
	Geom_Render_Clear();
	Render_List_Clear_Interface();

	return 0;
}

void Interface_Quit(void)
{
	Log_Add(1, "Quit interface");

	SDL_GL_DeleteContext(context);
	SDL_DestroyWindow(window);
	SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
}

