/**************************************************************************/
/*  shared_sound.cpp                                                      */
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

#include "shared_sound.h"

#include "embedded_sounds.gen.h"

#include "core/object/class_db.h"
#include "core/os/mutex.h"
#include "scene/resources/audio_stream_wav.h"

#include "modules/modules_enabled.gen.h"
#ifdef MODULE_MP3_ENABLED
#include "modules/mp3/audio_stream_mp3.h"
#endif
#ifdef MODULE_VORBIS_ENABLED
#include "modules/vorbis/audio_stream_ogg_vorbis.h"
#endif

static HashMap<String, Ref<AudioStream>> shared_sound_cache;
static Mutex shared_sound_cache_mutex;

void SharedSound::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_asset", "asset"), &SharedSound::set_asset);
	ClassDB::bind_method(D_METHOD("get_asset"), &SharedSound::get_asset);
	ClassDB::bind_static_method("SharedSound", D_METHOD("get_available_assets"), &SharedSound::get_available_assets);
	ClassDB::bind_static_method("SharedSound", D_METHOD("get_asset_id", "path"), &SharedSound::get_asset_id);
	ClassDB::bind_static_method("SharedSound", D_METHOD("get_asset_path", "id"), &SharedSound::get_asset_path);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "asset"), "set_asset", "get_asset");
}

void SharedSound::set_asset(const String &p_asset) {
	if (asset == p_asset) {
		return;
	}
	asset = p_asset;
	stream.unref();
	if (!asset.is_empty()) {
		MutexLock lock(shared_sound_cache_mutex);
		const Ref<AudioStream> *cached = shared_sound_cache.getptr(asset);
		if (cached) {
			stream = *cached;
		} else {
			for (int i = 0; i < embedded_sound_count; i++) {
				const EmbeddedSoundEntry &entry = embedded_sounds[i];
				if (asset != entry.name) {
					continue;
				}
				Vector<uint8_t> data;
				data.resize(entry.size);
				memcpy(data.ptrw(), entry.data, entry.size);
				const String extension = asset.get_extension();
				if (extension == "wav") {
					stream = AudioStreamWAV::load_from_buffer(data, Dictionary());
				}
#ifdef MODULE_MP3_ENABLED
				else if (extension == "mp3") {
					stream = AudioStreamMP3::load_from_buffer(data);
				}
#endif
#ifdef MODULE_VORBIS_ENABLED
				else if (extension == "ogg") {
					stream = AudioStreamOggVorbis::load_from_buffer(data);
				}
#endif
				if (stream.is_valid()) {
					shared_sound_cache.insert(asset, stream);
				}
				break;
			}
			if (stream.is_null()) {
				WARN_PRINT(vformat("Cannot load shared sound '%s'. Check that the asset is embedded, valid, and its decoder is enabled.", asset));
			}
		}
	}
	emit_changed();
}

String SharedSound::get_asset() const {
	return asset;
}
String SharedSound::get_asset_id(const String &p_path) {
	return p_path;
}
String SharedSound::get_asset_path(const String &p_id) {
	return p_id;
}

PackedStringArray SharedSound::get_available_assets() {
	PackedStringArray names;
	for (int i = 0; i < embedded_sound_count; i++) {
		names.push_back(String::utf8(embedded_sounds[i].name));
	}
	return names;
}

void SharedSound::clear_cache() {
	MutexLock lock(shared_sound_cache_mutex);
	shared_sound_cache.clear();
}

Ref<AudioStreamPlayback> SharedSound::instantiate_playback() {
	return stream.is_valid() ? stream->instantiate_playback() : Ref<AudioStreamPlayback>();
}
String SharedSound::get_stream_name() const {
	return asset.get_file();
}
double SharedSound::get_length() const {
	return stream.is_valid() ? stream->get_length() : 0;
}
bool SharedSound::is_monophonic() const {
	return stream.is_valid() && stream->is_monophonic();
}
double SharedSound::get_bpm() const {
	return stream.is_valid() ? stream->get_bpm() : 0;
}
bool SharedSound::has_loop() const {
	return stream.is_valid() && stream->has_loop();
}
int SharedSound::get_bar_beats() const {
	return stream.is_valid() ? stream->get_bar_beats() : 0;
}
int SharedSound::get_beat_count() const {
	return stream.is_valid() ? stream->get_beat_count() : 0;
}
Dictionary SharedSound::get_tags() const {
	return stream.is_valid() ? stream->get_tags() : Dictionary();
}
void SharedSound::get_parameter_list(List<Parameter> *r_parameters) {
	if (stream.is_valid()) {
		stream->get_parameter_list(r_parameters);
	}
}
