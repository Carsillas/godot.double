extends SceneTree

var failures := 0


func check(condition: bool, message: String) -> void:
	if not condition:
		push_error(message)
		failures += 1


func reference(value: String) -> String:
	return value.get_slice('"', 1)


func _initialize() -> void:
	run.call_deferred()


func run() -> void:
	var theme := ThemeDB.get_default_theme()
	var source := ProjectSettings.globalize_path("res://").path_join("../../theme/PossessionsTheme.tres").simplify_path()
	var text := FileAccess.get_file_as_string(source)
	check(not text.is_empty(), "Theme source is available for comparison")
	var textures := {}
	var styles := {}
	var current := ""
	var global_properties := false
	var texture_pattern := RegEx.new()
	texture_pattern.compile('path="res://Resources/Textures/Controls/([^"]+)" id="([^"]+)"')
	for raw in text.split("\n"):
		var line := raw.strip_edges()
		if line.begins_with("[ext_resource"):
			var found :=  texture_pattern.search(line)
			check(found != null, "Source contains only embedded texture dependencies")
			if found != null:
				textures[found.get_string(2)] = found.get_string(1)
		elif line.begins_with("[sub_resource"):
			current = line.get_slice('id="', 1).get_slice('"', 0)
			styles[current] = {}
		elif line == "[resource]":
			global_properties = true
		elif " = " in line:
			var key := line.get_slice(" = ", 0)
			var value := line.get_slice(" = ", 1)
			if not global_properties:
				styles[current][key] = value
			else:
				var actual = theme.get(key)
				if value.begins_with("SubResource"):
					check(actual is StyleBox, key + " is a style")
					if styles[reference(value)].is_empty():
						check(actual is StyleBoxEmpty, key + " is an empty style")
					if actual is StyleBoxTexture:
						for property in styles[reference(value)]:
							var expected: String = styles[reference(value)][property]
							if expected.begins_with("ExtResource"):
								check(actual.get(property) is SharedTexture, key + " uses SharedTexture")
								check(actual.get(property).asset == textures[reference(expected)], key + " texture path")
							else:
								check(actual.get(property) == str_to_var(expected), key + "/" + property)
				elif value.begins_with("ExtResource"):
					check(actual is SharedTexture and actual.asset == textures[reference(value)], key + " icon")
				else:
					check(actual == str_to_var(value), key + " matches source")
	check(not ThemeDB.fallback_font.get_font_name().contains("Compass"), "Game-only font is not embedded")
	check(theme.get_font("font", "Button") == ThemeDB.fallback_font, "Standard fallback font is preserved")
	check(theme.get_stylebox("disabled", "Button") is StyleBoxFlat, "Unspecified disabled style retains its standard appearance")
	var button := Button.new()
	var rich := RichButton.new()
	root.add_child(button)
	root.add_child(rich)
	for state in ["normal", "pressed", "hover"]:
		var expected_style := theme.get_stylebox(state, "Button")
		check(button.get_theme_stylebox(state) == expected_style, "Button inherits " + state)
		check(rich.get_theme_stylebox(state) == expected_style, "RichButton inherits " + state)
	check(theme.get_type_variation_base("close") == &"Button", "Close is a Button variation")
	for control in [button, rich]:
		control.theme_type_variation = &"rich_close" if control is RichButton else &"close"
	await process_frame
	for control in [button, rich]:
		for state in ["normal", "hover", "pressed", "hover_pressed", "disabled"]:
			check(control.get_theme_stylebox(state) == theme.get_stylebox(state, "close"), "Close variation resolves " + state)
		check(control.get_minimum_size() == Vector2(32, 32), "Empty close button matches the artwork size")
	button.free()
	rich.free()
	var field := LineEdit.new()
	root.add_child(field)
	check(field.get_theme_stylebox("normal") is StyleBoxTexture, "Controls resolve the built-in theme automatically")
	var custom := Theme.new()
	var custom_style := StyleBoxFlat.new()
	custom.set_stylebox("normal", "LineEdit", custom_style)
	field.theme = custom
	await process_frame
	await process_frame
	check(field.get_theme_stylebox("normal") == custom_style, "Game-specific theme overrides retain precedence")
	field.free()
	print("Possessions theme regression: ", "passed" if failures == 0 else "FAILED")
	quit(0 if failures == 0 else 1)
