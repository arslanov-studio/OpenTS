/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once


enum NativeWindowType
{
	NATIVE_WINDOW_DEFAULT,
	NATIVE_WINDOW_WAYLAND,
	NATIVE_WINDOW_GL_CONTEXT,
};


// The native handles bgfx needs to present into a window supplied by the application shell.
// Display is unused on platforms where the window identifies its display by itself.
// NATIVE_WINDOW_GL_CONTEXT means the shell owns an OpenGL ES context that is current on the
// calling thread and presents each frame itself; Display and Handle are unused.
struct NativeWindow
{
	NativeWindowType Type;
	void * Display;
	void * Handle;
};
