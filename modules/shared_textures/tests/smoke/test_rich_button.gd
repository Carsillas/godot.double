extends SceneTree

var failures := 0
var button: RichButton


func check(condition: bool, message: String) -> void:
	if not condition:
		push_error(message)
		failures += 1


func motion(position: Vector2) -> void:
	var event := InputEventMouseMotion.new()
	event.position = position
	event.global_position = position
	root.push_input(event, true)
	await process_frame
	await process_frame


func click(pressed: bool) -> void:
	var event := InputEventMouseButton.new()
	event.position = Vector2(140, 120)
	event.global_position = event.position
	event.button_index = MOUSE_BUTTON_LEFT
	event.pressed = pressed
	root.push_input(event, true)
	await process_frame
	await process_frame


func _initialize() -> void:
	run.call_deferred()


func run() -> void:
	root.size = Vector2i(640, 480)
	root.notify_mouse_entered()
	button = RichButton.new()
	button.position = Vector2(100, 100)
	button.size = Vector2(160, 60)
	button.text = "RichButton"
	var content := Label.new()
	content.text = "Child"
	content.position = Vector2(10, 10)
	content.mouse_filter = Control.MOUSE_FILTER_IGNORE
	button.add_child(content)
	root.add_child(button)
	var sound := AudioStreamWAV.new()
	sound.format = AudioStreamWAV.FORMAT_16_BITS
	var silence := PackedByteArray()
	silence.resize(88200)
	sound.data = silence
	button.mouse_enter_sound = sound
	button.mouse_exit_sound = sound
	button.button_down_sound = sound
	button.button_up_sound = sound
	button.sound_volume_db = -6
	await process_frame
	await motion(Vector2(500, 400))
	check(button.offset_transform_position == Vector2.ZERO, "Rest offset")
	await motion(Vector2(140, 120))
	check(button.offset_transform_position == Vector2(0, -1), "Hover lift")
	check(button.position == Vector2(100, 100), "Layout position remains stable")
	check(content.position == Vector2(10, 10), "Child layout is preserved")
	check(button.offset_transform_visual_only, "Hitbox remains at its rest position")
	await click(true)
	check(button.offset_transform_position == Vector2.ZERO, "Held button rests")
	await click(false)
	check(button.offset_transform_position == Vector2(0, -1), "Release raises hovered button")
	button.disabled = true
	await process_frame
	await process_frame
	check(button.offset_transform_position == Vector2.ZERO, "Disabled button rests")
	button.disabled = false
	button.toggle_mode = true
	button.set_pressed_no_signal(true)
	await process_frame
	await process_frame
	check(button.offset_transform_position == Vector2.ZERO, "Silently toggled button rests")
	button.set_pressed_no_signal(false)
	await process_frame
	await process_frame
	check(button.offset_transform_position == Vector2(0, -1), "Untoggled hovered button rises")
	button.toggle_mode = false
	button.grab_focus()
	var key := InputEventKey.new()
	key.keycode = KEY_SPACE
	key.pressed = true
	root.push_input(key, true)
	await process_frame
	await process_frame
	check(button.offset_transform_position == Vector2.ZERO, "Keyboard press rests")
	key = InputEventKey.new()
	key.keycode = KEY_SPACE
	key.pressed = false
	root.push_input(key, true)
	await process_frame
	await process_frame
	check(button.offset_transform_position == Vector2(0, -1), "Keyboard release restores hover lift")
	button.hover_lift = 2
	check(button.offset_transform_position == Vector2(0, -2), "Configurable lift")
	await motion(Vector2(500, 400))
	check(button.offset_transform_position == Vector2.ZERO, "Exit restores rest")
	var players := 0
	for child in button.get_children(true):
		if child is AudioStreamPlayer:
			players += 1
			check(child.stream == sound, "Event player uses configured stream")
			check(child.volume_db == -6, "Sound volume is applied")
			check(child.playing, "Sound event starts playback")
			child.stop()
	check(players == 4, "All four sound events played")
	var embedded := SharedSound.new()
	embedded.asset = "examples/confirm.wav"
	button.button_down_sound = embedded
	await motion(Vector2(140, 120))
	await click(true)
	var shared_played := false
	for child in button.get_children(true):
		if child is AudioStreamPlayer and child.stream == embedded:
			shared_played = child.playing
	check(shared_played, "RichButton plays an embedded SharedSound")
	await click(false)
	for child in button.get_children(true):
		if child is AudioStreamPlayer:
			child.stop()
	button.queue_free()
	await process_frame
	# Let the audio mixer release stopped overlapping playbacks before shutdown.
	await create_timer(0.1).timeout
	print("RichButton regression: ", "passed" if failures == 0 else "FAILED")
	quit(0 if failures == 0 else 1)
