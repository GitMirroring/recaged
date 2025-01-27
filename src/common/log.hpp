/*
 * ReCaged - a Free Software, Futuristic, Racing Game
 *
 * Copyright (C) 2009, 2010, 2011, 2012, 2014, 2025 Mats Wahlberg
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

//print text to logs

#ifndef _ReCaged_PRINTLOG_H
#define _ReCaged_PRINTLOG_H

//starting size for lines, also for logging to RAM
//(increased dynamically if needed)
#define LOG_BUFFER_SIZE 1024

//configuration
void Log_Init();
//enable/disable storing of log in ram
void Log_RAM(bool);
//enable/disable log file
bool Log_File(const char *file);
//set verbosity level (relative to current)
void Log_Change_Verbosity(int);
//Log_File();
void Log_Quit();

//normal append to log
void Log_Add (int, const char*, ...) __attribute__((format(printf, 2, 3)));

//wrappers for popular text output functions
void Log_printf (int, const char*, ...) __attribute__((format(printf, 2, 3)));
void Log_puts (int, const char*);

#endif
