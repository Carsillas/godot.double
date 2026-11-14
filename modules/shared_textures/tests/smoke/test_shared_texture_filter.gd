extends SceneTree

var failures := 0


func check(condition: bool, message: String) -> void:
	if not condition:
		push_error(message)
		failures += 1


func is_source_color(pixel: Color, first: Color, second: Color) -> bool:
	return pixel.is_equal_approx(first) or pixel.is_equal_approx(second)


func _initialize() -> void:
	run.call_deferred()


func run() -> void:
	if DisplayServer.get_name() == "headless":
		push_error("Filtering regression requires a GPU renderer; omit --headless.")
		quit(1)
		return
	var texture := SharedTexture.new()
	texture.asset = "examples/checker.svg"
	var image := texture.get_image()
	var first := image.get_pixel(4, 4)
	var second := image.get_pixel(20, 4)
	var viewport := SubViewport.new()
	viewport.size = Vector2i(66, 264)
	viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	viewport.canvas_item_default_texture_filter = Viewport.DEFAULT_CANVAS_ITEM_TEXTURE_FILTER_LINEAR
	root.add_child(viewport)
	# A non-integer enlargement places the quadrant boundary between texels.
	var rect := TextureRect.new()
	rect.texture = texture
	rect.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	rect.size = Vector2(65, 65)
	rect.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	viewport.add_child(rect)
	var panel := Panel.new()
	var style := StyleBoxTexture.new()
	style.texture = texture
	panel.add_theme_stylebox_override("panel", style)
	panel.position = Vector2(0, 66)
	panel.size = Vector2(65, 65)
	panel.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	viewport.add_child(panel)
	var polygon := Polygon2D.new()
	polygon.texture = texture
	polygon.polygon = PackedVector2Array([Vector2(0, 0), Vector2(65, 0), Vector2(65, 65), Vector2(0, 65)])
	polygon.uv = PackedVector2Array([Vector2(0, 0), Vector2(32, 0), Vector2(32, 32), Vector2(0, 32)])
	polygon.position = Vector2(0, 132)
	polygon.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	viewport.add_child(polygon)
	var baseline := TextureRect.new()
	baseline.texture = ImageTexture.create_from_image(image)
	baseline.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	baseline.position = Vector2(0, 198)
	baseline.size = Vector2(65, 65)
	baseline.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	viewport.add_child(baseline)
	await process_frame
	await RenderingServer.frame_post_draw
	var rendered := viewport.get_texture().get_image()
	check(not is_source_color(rendered.get_pixel(32, 8), first, second), "TextureRect honors linear filtering")
	check(not is_source_color(rendered.get_pixel(32, 74), first, second), "StyleBoxTexture honors linear filtering")
	check(not is_source_color(rendered.get_pixel(32, 140), first, second), "Raw image RID draws honor linear filtering")
	check(not is_source_color(rendered.get_pixel(32, 206), first, second), "Ordinary ImageTexture still uses linear filtering")
	rect.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	panel.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	polygon.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	await process_frame
	await RenderingServer.frame_post_draw
	rendered = viewport.get_texture().get_image()
	check(is_source_color(rendered.get_pixel(32, 8), first, second), "TextureRect honors nearest filtering")
	check(is_source_color(rendered.get_pixel(32, 74), first, second), "StyleBoxTexture honors nearest filtering")
	check(is_source_color(rendered.get_pixel(32, 140), first, second), "Raw image RID draws honor nearest filtering")
	var raw := RenderingServer.texture_2d_get(texture.get_rid())
	check(raw != null and raw.get_size() == image.get_size(), "RID remains a regular image texture")
	viewport.queue_free()
	await process_frame
	print("SharedTexture filtering regression: ", "passed" if failures == 0 else "FAILED")
	quit(0 if failures == 0 else 1)
