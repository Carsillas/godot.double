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
	var viewport := SubViewport.new()
	viewport.size = Vector2i(160, 80)
	viewport.transparent_bg = true
	viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	root.add_child(viewport)
	var display := ItemIconDisplay.new()
	display.size = Vector2(80, 80)
	var image := Image.create_empty(20, 10, false, Image.FORMAT_RGBA8)
	image.fill(Color.RED)
	display.texture = ImageTexture.create_from_image(image)
	viewport.add_child(display)
	var rendered := await capture(viewport)
	check(rendered.get_pixel(40, 40).r > 0.99, "Icon draws")
	check(rendered.get_pixel(40, 10).a < 0.01, "Aspect ratio is preserved and centered")
	var background := StyleBoxFlat.new()
	background.bg_color = Color.BLUE
	display.add_theme_stylebox_override("icon_background", background)
	rendered = await capture(viewport)
	check(rendered.get_pixel(40, 10).b > 0.99 and rendered.get_pixel(40, 40).r > 0.99, "Theme background is beneath icon")
	display.count = 23
	rendered = await capture(viewport)
	var white_pixels := 0
	for y in range(50, 80):
		for x in range(40, 80):
			var color := rendered.get_pixel(x, y)
			if color.r > 0.8 and color.g > 0.8 and color.b > 0.8:
				white_pixels += 1
	check(white_pixels > 5, "Count renders over icon area")
	var shared := SharedTexture.new()
	shared.asset = "examples/checker.svg"
	display.texture = shared
	display.count = 1
	rendered = await capture(viewport)
	check(rendered.get_pixel(40, 40).a > 0.99, "SharedTexture renders")
	viewport.queue_free()
	await process_frame
	print("ItemIconDisplay pixel regression: ", "passed" if failures == 0 else "FAILED")
	quit(0 if failures == 0 else 1)
