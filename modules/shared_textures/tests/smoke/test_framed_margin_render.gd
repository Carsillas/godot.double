extends SceneTree

var failures := 0


func check(condition: bool, message: String) -> void:
	if not condition:
		push_error(message)
		failures += 1


func _initialize() -> void:
	run.call_deferred()


func capture(viewport: SubViewport) -> Image:
	await process_frame
	await RenderingServer.frame_post_draw
	return viewport.get_texture().get_image()


func run() -> void:
	if DisplayServer.get_name() == "headless":
		push_error("This pixel regression requires a GPU renderer.")
		quit(1)
		return
	var viewport := SubViewport.new()
	viewport.size = Vector2i(112, 112)
	viewport.transparent_bg = true
	viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	root.add_child(viewport)
	var mask_image := Image.create_empty(16, 16, false, Image.FORMAT_RGBA8)
	mask_image.fill(Color(0, 0, 0, 0))
	mask_image.fill_rect(Rect2i(2, 2, 12, 12), Color.WHITE)
	mask_image.fill_rect(Rect2i(7, 7, 2, 2), Color(0, 0, 0, 0))
	var frame_image := Image.create_empty(16, 16, false, Image.FORMAT_RGBA8)
	frame_image.fill(Color.BLUE)
	var frame := FramedMarginContainer.new()
	frame.position = Vector2(8, 8)
	frame.size = Vector2(64, 64)
	var frame_style := StyleBoxTexture.new()
	frame_style.draw_center = false
	var mask_style := StyleBoxTexture.new()
	frame.add_theme_stylebox_override("frame", frame_style)
	frame.add_theme_stylebox_override("mask", mask_style)
	for side in ["left", "top", "right", "bottom"]:
		frame.add_theme_constant_override("margin_" + side, 0)
	for side in [SIDE_LEFT, SIDE_TOP, SIDE_RIGHT, SIDE_BOTTOM]:
		frame_style.set_texture_margin(side, 4)
		mask_style.set_texture_margin(side, 4)
	frame_style.texture = ImageTexture.create_from_image(frame_image)
	mask_style.texture = ImageTexture.create_from_image(mask_image)
	var content := ColorRect.new()
	content.color = Color.RED
	frame.add_child(content)
	viewport.add_child(frame)
	await process_frame
	var rendered: Image = await capture(viewport)
	check(rendered.get_pixel(40, 40).a < 0.01, "Mask hole clips content")
	check(rendered.get_pixel(24, 24).r > 0.99, "Opaque mask reveals content")
	check(rendered.get_pixel(9, 40).b > 0.99, "Frame draws outside mask alpha")
	check(rendered.get_pixel(11, 40).b > 0.99, "Foreground frame overlays content")
	check(rendered.get_pixel(7, 40).a < 0.01, "No drawing outside bounds")
	var backdrop := ColorRect.new()
	backdrop.size = viewport.size
	backdrop.color = Color.BLUE
	viewport.add_child(backdrop)
	viewport.move_child(backdrop, 0)
	content.hide()
	frame.add_theme_color_override("background_color", Color(0, 1, 0, 0.5))
	rendered = await capture(viewport)
	check(rendered.get_pixel(40, 40).is_equal_approx(Color.BLUE), "Mask hole clips background")
	var background := rendered.get_pixel(24, 24)
	check(absf(background.g - 0.5) < 0.02 and absf(background.b - 0.5) < 0.02, "Theme override fills masked background with alpha")
	check(rendered.get_pixel(9, 40).b > 0.99, "Frame draws over background")
	frame.add_theme_color_override("background_color", Color.TRANSPARENT)
	rendered = await capture(viewport)
	check(rendered.get_pixel(24, 24).is_equal_approx(Color.BLUE), "Transparent theme override disables background")
	backdrop.free()
	content.show()
	frame.size = Vector2(96, 96)
	rendered = await capture(viewport)
	check(rendered.get_pixel(56, 56).a < 0.01, "Nine-patch mask follows resize")
	check(rendered.get_pixel(9, 40).b > 0.99, "Frame patch margin remains fixed")
	frame.add_theme_stylebox_override("mask", StyleBoxEmpty.new())
	rendered = await capture(viewport)
	check(rendered.get_pixel(56, 56).r > 0.99, "Clearing mask restores unmasked rendering")
	var empty := StyleBoxTexture.new()
	empty.texture = SharedTexture.new()
	frame.add_theme_stylebox_override("mask", empty)
	rendered = await capture(viewport)
	check(rendered.get_pixel(56, 56).r > 0.99, "Unselected SharedTexture does not hide content")
	frame.add_theme_stylebox_override("frame", StyleBoxEmpty.new())
	rendered = await capture(viewport)
	check(rendered.get_pixel(9, 40).r > 0.99, "Clearing frame exposes child content")
	viewport.queue_free()
	await process_frame
	print("FramedMarginContainer pixel regression: ", "passed" if failures == 0 else "FAILED")
	quit(0 if failures == 0 else 1)
