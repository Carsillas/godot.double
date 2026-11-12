/**************************************************************************/
/*  rich_button.h                                                         */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

#include "scene/gui/button.h"
#include "servers/audio/audio_stream.h"

class AudioStreamPlayer;

class RichButton : public Button {
	GDCLASS(RichButton, Button);

	enum SoundEvent { MOUSE_ENTER,
		MOUSE_EXIT,
		BUTTON_DOWN,
		BUTTON_UP,
		SOUND_COUNT };
	Ref<AudioStream> sounds[SOUND_COUNT];
	AudioStreamPlayer *players[SOUND_COUNT] = {};
	StringName sound_bus = "Master";
	float sound_volume_db = 0;
	bool mouse_inside = false;
	bool held = false;
	float hover_lift = 1;

	void _mouse_entered();
	void _mouse_exited();
	void _button_down();
	void _button_up();
	void _update_lift();
	void _play_sound(SoundEvent p_event);

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	void set_mouse_enter_sound(const Ref<AudioStream> &p_stream);
	Ref<AudioStream> get_mouse_enter_sound() const;
	void set_mouse_exit_sound(const Ref<AudioStream> &p_stream);
	Ref<AudioStream> get_mouse_exit_sound() const;
	void set_button_down_sound(const Ref<AudioStream> &p_stream);
	Ref<AudioStream> get_button_down_sound() const;
	void set_button_up_sound(const Ref<AudioStream> &p_stream);
	Ref<AudioStream> get_button_up_sound() const;
	void set_sound_bus(const StringName &p_bus);
	StringName get_sound_bus() const;
	void set_sound_volume_db(float p_volume);
	float get_sound_volume_db() const;
	void set_hover_lift(float p_pixels);
	float get_hover_lift() const;

	RichButton();
};
