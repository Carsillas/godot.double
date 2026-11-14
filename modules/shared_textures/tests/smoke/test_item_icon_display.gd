extends SceneTree

var failures := 0

func check(condition: bool, message: String) -> void:
	if not condition:
		push_error(message)
		failures += 1

func _initialize() -> void:
	run.call_deferred()

func run() -> void:
	var display := ItemIconDisplay.new()
	var shared := SharedTexture.new()
	shared.asset = "examples/checker.svg"
	display.texture = shared
	root.add_child(display)
	await process_frame
	check(display.texture == shared, "Accepts SharedTexture")
	check(display.count == 1, "Default count is one")
	check(not display.has_method("set_text") and display.get_node_or_null("Text") == null, "No name property or internal name label")
	check(display.mouse_filter == Control.MOUSE_FILTER_IGNORE, "Input passes to enclosing controls")
	check(display.get_child_count() == 0 and display.get_child_count(true) == 2, "Implementation children are internal")
	check(display.get_minimum_size() == Vector2(40, 40), "Theme gives a 40 pixel minimum")
	var icon := display.get_node("Icon") as TextureRect
	var count_label := display.get_node("Count") as Label
	check(not count_label.visible, "Single item hides count")
	display.count = 25
	check(count_label.visible and count_label.text == "25", "Stack count updates immediately")
	display.count = 0
	check(not count_label.visible and display.texture == shared, "Zero hides count and preserves texture")
	display.count = 9223372036854775807
	check(count_label.text == "9223372036854775807", "Count preserves large integer values")
	display.size = Vector2(200, 80)
	display.layout_direction = Control.LAYOUT_DIRECTION_RTL
	await process_frame
	check(icon.position == Vector2.ZERO and icon.size == display.size, "Icon fills control in RTL")
	display.layout_direction = Control.LAYOUT_DIRECTION_LTR
	display.add_theme_constant_override("icon_size", 64)
	display.add_theme_constant_override("count_offset_x", 3)
	display.add_theme_constant_override("count_offset_y", 4)
	display.add_theme_font_size_override("count_font_size", 24)
	display.add_theme_color_override("count_color", Color.YELLOW)
	await process_frame
	await process_frame
	check(count_label.get_theme_font_size("font_size") == 24 and count_label.get_theme_color("font_color") == Color.YELLOW, "Count receives themed font and color")
	check(is_equal_approx(count_label.position.x, -3), "Count offset moves overlay")
	await process_frame
	check(icon.position == Vector2.ZERO and icon.size == display.size, "Icon-only layout fills available rectangle")
	check(display.get_minimum_size() == Vector2(64, 64), "Icon minimum ignores texture resolution and count width")
	display.texture = null
	check(display.texture == null, "Texture can be cleared")
	display.texture = shared
	display.count = 12
	var scene := PackedScene.new()
	check(scene.pack(display) == OK, "Node packs as a scene")
	var copy := scene.instantiate() as ItemIconDisplay
	check(copy != null and copy.get_child_count() == 0 and copy.get_child_count(true) == 2, "Internal children are recreated once")
	check(copy.texture == shared and copy.count == 12, "Content survives scene serialization")
	copy.free()
	display.free()
	print("ItemIconDisplay regression: ", "passed" if failures == 0 else "FAILED")
	quit(0 if failures == 0 else 1)
