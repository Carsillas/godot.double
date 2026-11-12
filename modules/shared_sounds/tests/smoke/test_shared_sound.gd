extends SceneTree

var failures := 0


func check(condition: bool, message: String) -> void:
	if not condition:
		push_error(message)
		failures += 1


func _initialize() -> void:
	run.call_deferred()


func run() -> void:
	var sound := SharedSound.new()
	check(sound.asset.is_empty() and sound.get_length() == 0, "Empty sound")
	check(SharedSound.get_available_assets().has("examples/confirm.wav"), "Sample is embedded")
	for asset in SharedSound.get_available_assets():
		var embedded := SharedSound.new()
		embedded.asset = asset
		check(embedded.get_length() > 0, "Codec loads: " + asset)
		var voice := embedded.instantiate_playback()
		check(voice != null, "Codec instantiates playback: " + asset)
		if voice != null:
			voice.start()
			var audible := false
			for sample in voice.mix_audio(1.0, 1024):
				if absf(sample.x) > 0.0001:
					audible = true
			check(audible, "Codec produces audio: " + asset)
			voice.stop()
	sound.asset = "examples/confirm.wav"
	check(is_equal_approx(sound.get_length(), 0.1), "WAV duration")
	var other := SharedSound.new()
	other.asset = sound.asset
	var first := sound.instantiate_playback()
	var second := other.instantiate_playback()
	check(first != null and second != null and first != second, "Independent playback instances")
	if first != null and second != null:
		first.start()
		second.start()
		var samples := first.mix_audio(1.0, 256)
		var audible := false
		for sample in samples:
			if absf(sample.x) > 0.0001:
				audible = true
		check(audible, "Playback decodes audible samples")
		first.stop()
		check(second.is_playing(), "Stopping one voice does not stop another")
		# Retargeting a wrapper must not invalidate a playback already in use.
		sound.asset = ""
		check(other.get_length() > 0 and second.is_playing(), "Clearing a resource preserves other voices")
		second.stop()
	sound.asset = "examples/confirm.wav"
	var path := "user://shared_sound_regression.tres"
	check(ResourceSaver.save(sound, path) == OK, "Save selection")
	var loaded := ResourceLoader.load(path, "", ResourceLoader.CACHE_MODE_IGNORE) as SharedSound
	check(loaded != null and loaded.asset == sound.asset and loaded.get_length() == sound.get_length(), "Round-trip path and audio")
	DirAccess.remove_absolute(path)
	var player := AudioStreamPlayer.new()
	root.add_child(player)
	player.stream = sound
	player.play()
	check(player.playing, "AudioStreamPlayer accepts SharedSound")
	player.stop()
	player.queue_free()
	sound.asset = "missing/sound.wav"
	check(sound.asset == "missing/sound.wav" and sound.get_length() == 0, "Missing paths are retained")
	check(ResourceSaver.save(sound, path) == OK, "Save missing path")
	loaded = ResourceLoader.load(path, "", ResourceLoader.CACHE_MODE_IGNORE) as SharedSound
	check(loaded != null and loaded.asset == sound.asset, "Round-trip missing path")
	DirAccess.remove_absolute(path)
	sound.asset = ""
	check(sound.get_length() == 0, "Clear sound")
	await process_frame
	await create_timer(0.1).timeout
	print("SharedSound regression: ", "passed" if failures == 0 else "FAILED")
	quit(0 if failures == 0 else 1)
