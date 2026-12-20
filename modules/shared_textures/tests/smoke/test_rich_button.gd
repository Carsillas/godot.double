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


func check_lift(expected: int, message: String) -> void:
	if DisplayServer.get_name() == "headless":
		return
	await RenderingServer.frame_post_draw
	var image := root.get_texture().get_image()
	check(image.get_pixel(110, 110 - expected).g > 0.95, message)
	check(image.get_pixel(110, 109 - expected).b > 0.95, "Content starts at the expected pixel")
	check(image.get_pixel(140, 100).b > 0.95 and image.get_pixel(140, 99).b < 0.95, "Button style stays at its original position")


func _initialize() -> void:
	run.call_deferred()


func run() -> void:
	root.size = Vector2i(640, 480)
	RenderingServer.set_default_clear_color(Color.BLACK)
	root.notify_mouse_entered()
	button = RichButton.new()
	button.position = Vector2(100, 100)
	button.size = Vector2(160, 60)
	var style := StyleBoxFlat.new()
	style.bg_color = Color.BLUE
	for state in ["normal", "hover", "pressed", "hover_pressed", "disabled"]:
		button.add_theme_stylebox_override(state, style)
	button.add_theme_stylebox_override("focus", StyleBoxEmpty.new())
	var content := ColorRect.new()
	content.color = Color.GREEN
	content.size = Vector2(10, 10)
	content.position = Vector2(10, 10)
	content.mouse_filter = Control.MOUSE_FILTER_IGNORE
	button.add_child(content)
	root.add_child(button)
	await process_frame
	await motion(Vector2(500, 400))
	await check_lift(0, "Rest offset")
	await motion(Vector2(140, 120))
	await check_lift(1, "Hover lift")
	check(button.position == Vector2(100, 100), "Layout position remains stable")
	check(content.position == Vector2(10, 10), "Child layout is preserved")
	check(content.global_position == Vector2(110, 110), "Hitbox remains at its rest position")
	await click(true)
	await check_lift(0, "Held button rests")
	await click(false)
	await check_lift(1, "Release raises hovered button")
	button.disabled = true
	await process_frame
	await process_frame
	await check_lift(0, "Disabled button rests")
	button.disabled = false
	button.toggle_mode = true
	button.set_pressed_no_signal(true)
	await process_frame
	await process_frame
	await check_lift(0, "Silently toggled button rests")
	button.set_pressed_no_signal(false)
	await process_frame
	await process_frame
	await check_lift(1, "Untoggled hovered button rises")
	button.toggle_mode = false
	button.grab_focus()
	var key := InputEventKey.new()
	key.keycode = KEY_SPACE
	key.pressed = true
	root.push_input(key, true)
	await process_frame
	await process_frame
	await check_lift(0, "Keyboard press rests")
	key = InputEventKey.new()
	key.keycode = KEY_SPACE
	key.pressed = false
	root.push_input(key, true)
	await process_frame
	await process_frame
	await check_lift(1, "Keyboard release restores hover lift")
	button.hover_lift = 2
	await check_lift(2, "Configurable lift")
	await motion(Vector2(500, 400))
	await check_lift(0, "Exit restores rest")
	button.queue_free()
	await process_frame
	print("RichButton regression: ", "passed" if failures == 0 else "FAILED")
	quit(0 if failures == 0 else 1)
