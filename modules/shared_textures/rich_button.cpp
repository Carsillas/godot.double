/**************************************************************************/
/*  rich_button.cpp                                                       */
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

#include "rich_button.h"

#include "core/config/engine.h"
#include "core/object/callable_mp.h"
#include "core/object/class_db.h"
#include "scene/audio/audio_stream_player.h"

void RichButton::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_mouse_enter_sound", "stream"), &RichButton::set_mouse_enter_sound);
	ClassDB::bind_method(D_METHOD("get_mouse_enter_sound"), &RichButton::get_mouse_enter_sound);
	ClassDB::bind_method(D_METHOD("set_mouse_exit_sound", "stream"), &RichButton::set_mouse_exit_sound);
	ClassDB::bind_method(D_METHOD("get_mouse_exit_sound"), &RichButton::get_mouse_exit_sound);
	ClassDB::bind_method(D_METHOD("set_button_down_sound", "stream"), &RichButton::set_button_down_sound);
	ClassDB::bind_method(D_METHOD("get_button_down_sound"), &RichButton::get_button_down_sound);
	ClassDB::bind_method(D_METHOD("set_button_up_sound", "stream"), &RichButton::set_button_up_sound);
	ClassDB::bind_method(D_METHOD("get_button_up_sound"), &RichButton::get_button_up_sound);
	ClassDB::bind_method(D_METHOD("set_sound_bus", "bus"), &RichButton::set_sound_bus);
	ClassDB::bind_method(D_METHOD("get_sound_bus"), &RichButton::get_sound_bus);
	ClassDB::bind_method(D_METHOD("set_sound_volume_db", "volume"), &RichButton::set_sound_volume_db);
	ClassDB::bind_method(D_METHOD("get_sound_volume_db"), &RichButton::get_sound_volume_db);
	ClassDB::bind_method(D_METHOD("set_hover_lift", "pixels"), &RichButton::set_hover_lift);
	ClassDB::bind_method(D_METHOD("get_hover_lift"), &RichButton::get_hover_lift);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "hover_lift", PROPERTY_HINT_RANGE, "0,16,1,or_greater,suffix:px"), "set_hover_lift", "get_hover_lift");
	ADD_GROUP("Sounds", "");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "mouse_enter_sound", PROPERTY_HINT_RESOURCE_TYPE, "AudioStream"), "set_mouse_enter_sound", "get_mouse_enter_sound");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "mouse_exit_sound", PROPERTY_HINT_RESOURCE_TYPE, "AudioStream"), "set_mouse_exit_sound", "get_mouse_exit_sound");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "button_down_sound", PROPERTY_HINT_RESOURCE_TYPE, "AudioStream"), "set_button_down_sound", "get_button_down_sound");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "button_up_sound", PROPERTY_HINT_RESOURCE_TYPE, "AudioStream"), "set_button_up_sound", "get_button_up_sound");
	ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "sound_bus"), "set_sound_bus", "get_sound_bus");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "sound_volume_db", PROPERTY_HINT_RANGE, "-80,24,0.1,suffix:dB"), "set_sound_volume_db", "get_sound_volume_db");
}

void RichButton::_update_lift() {
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	const bool raised = is_visible_in_tree() && mouse_inside && !held && !is_disabled() && !is_pressed() && !is_pressing();
	const Vector2 offset(0, raised ? -hover_lift : 0);
	if (get_offset_transform_position() != offset) {
		set_offset_transform_position(offset);
	}
}

void RichButton::_play_sound(SoundEvent p_event) {
	if (Engine::get_singleton()->is_editor_hint() || !is_inside_tree() || is_queued_for_deletion() || is_disabled() || sounds[p_event].is_null()) {
		return;
	}
	if (!players[p_event]) {
		players[p_event] = memnew(AudioStreamPlayer);
		players[p_event]->set_max_polyphony(4);
		add_child(players[p_event], false, INTERNAL_MODE_BACK);
	}
	if (!players[p_event]->is_inside_tree()) {
		return;
	}
	if (players[p_event]->get_stream() != sounds[p_event]) {
		players[p_event]->set_stream(sounds[p_event]);
	}
	players[p_event]->set_bus(sound_bus);
	players[p_event]->set_volume_db(sound_volume_db);
	players[p_event]->play();
}

void RichButton::_mouse_entered() {
	mouse_inside = true;
	_update_lift();
	_play_sound(MOUSE_ENTER);
}

void RichButton::_mouse_exited() {
	mouse_inside = false;
	_update_lift();
	_play_sound(MOUSE_EXIT);
}

void RichButton::_button_down() {
	held = true;
	_update_lift();
	_play_sound(BUTTON_DOWN);
}

void RichButton::_button_up() {
	held = false;
	_update_lift();
	_play_sound(BUTTON_UP);
}

void RichButton::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			set_process_internal(!Engine::get_singleton()->is_editor_hint());
		} break;
		case NOTIFICATION_INTERNAL_PROCESS: {
			// Also catch disabled changes and silent toggle changes, which emit no state signal.
			if (!is_pressing()) {
				held = false;
			}
			_update_lift();
		} break;
		case NOTIFICATION_EXIT_TREE: {
			mouse_inside = false;
			held = false;
			set_offset_transform_position(Vector2());
		} break;
	}
}

#define SOUND_ACCESSORS(m_name, m_event) \
	void RichButton::set_##m_name(const Ref<AudioStream> &p_stream) { \
		sounds[m_event] = p_stream; \
	} \
	Ref<AudioStream> RichButton::get_##m_name() const { \
		return sounds[m_event]; \
	}

SOUND_ACCESSORS(mouse_enter_sound, MOUSE_ENTER)
SOUND_ACCESSORS(mouse_exit_sound, MOUSE_EXIT)
SOUND_ACCESSORS(button_down_sound, BUTTON_DOWN)
SOUND_ACCESSORS(button_up_sound, BUTTON_UP)

#undef SOUND_ACCESSORS

void RichButton::set_sound_bus(const StringName &p_bus) {
	sound_bus = p_bus;
}
StringName RichButton::get_sound_bus() const {
	return sound_bus;
}
void RichButton::set_sound_volume_db(float p_volume) {
	sound_volume_db = p_volume;
}
float RichButton::get_sound_volume_db() const {
	return sound_volume_db;
}
void RichButton::set_hover_lift(float p_pixels) {
	ERR_FAIL_COND(!Math::is_finite(p_pixels) || p_pixels < 0);
	hover_lift = p_pixels;
	_update_lift();
}
float RichButton::get_hover_lift() const {
	return hover_lift;
}

RichButton::RichButton() {
	set_offset_transform_enabled(true);
	set_offset_transform_visual_only(true);
	connect("mouse_entered", callable_mp(this, &RichButton::_mouse_entered));
	connect("mouse_exited", callable_mp(this, &RichButton::_mouse_exited));
	connect("button_down", callable_mp(this, &RichButton::_button_down));
	connect("button_up", callable_mp(this, &RichButton::_button_up));
}
