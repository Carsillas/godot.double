/**************************************************************************/
/*  shared_sound.h                                                        */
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

#include "servers/audio/audio_stream.h"

class SharedSound : public AudioStream {
	GDCLASS(SharedSound, AudioStream);

	String asset;
	Ref<AudioStream> stream;

protected:
	static void _bind_methods();

public:
	void set_asset(const String &p_asset);
	String get_asset() const;
	static PackedStringArray get_available_assets();
	static String get_asset_id(const String &p_path);
	static String get_asset_path(const String &p_id);
	static void clear_cache();

	Ref<AudioStreamPlayback> instantiate_playback() override;
	String get_stream_name() const override;
	double get_length() const override;
	bool is_monophonic() const override;
	double get_bpm() const override;
	bool has_loop() const override;
	int get_bar_beats() const override;
	int get_beat_count() const override;
	Dictionary get_tags() const override;
	void get_parameter_list(List<Parameter> *r_parameters) override;
	bool is_meta_stream() const override { return true; }
};
