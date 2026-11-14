extends SceneTree

var failures := 0


func check(condition: bool, message: String) -> void:
	if not condition:
		push_error(message)
		failures += 1


func _initialize() -> void:
	run.call_deferred()


func run() -> void:
	var frame := FramedMarginContainer.new()
	frame.size = Vector2(100, 80)
	frame.add_theme_constant_override("margin_left", 5)
	frame.add_theme_constant_override("margin_top", 6)
	frame.add_theme_constant_override("margin_right", 7)
	frame.add_theme_constant_override("margin_bottom", 8)
	var child := ColorRect.new()
	child.name = "Content"
	child.custom_minimum_size = Vector2(20, 30)
	frame.add_child(child)
	child.owner = frame
	root.add_child(frame)
	await process_frame
	await process_frame
	check(child.position == Vector2(5, 6), "MarginContainer positions content normally")
	check(child.size == Vector2(88, 66), "MarginContainer sizes content normally")
	check(frame.get_combined_minimum_size() == Vector2(32, 44), "Content minimum includes normal margins")
	check(frame.get_child_count(true) == 1 and child.get_parent() == frame, "No internal scene-tree wrapper")
	var default_frame := frame.get_theme_stylebox("frame") as StyleBoxTexture
	check(default_frame != null and default_frame.texture.asset == "framed_margin_container/frame.png", "Default frame comes from theme")
	var default_mask := frame.get_theme_stylebox("mask") as StyleBoxTexture
	check(default_mask != null and default_mask.texture.asset == "framed_margin_container/mask.png", "Default mask comes from theme")
	var packed := PackedScene.new()
	check(packed.pack(frame) == OK, "Container packs normally")
	var instance := packed.instantiate() as FramedMarginContainer
	check(instance != null and instance.get_child_count() == 1, "Saved scene has only authored children")
	check(instance.get_node_or_null("Content") != null, "Authored node paths survive instantiation")
	instance.free()
	frame.size = Vector2(140, 100)
	await process_frame
	await process_frame
	check(child.size == Vector2(128, 86), "Resizing lays out children")
	var empty := StyleBoxEmpty.new()
	frame.add_theme_stylebox_override("frame", empty)
	frame.add_theme_stylebox_override("mask", empty)
	await process_frame
	await process_frame
	check(frame.get_theme_stylebox("frame") == empty, "Per-node frame override works")
	frame.remove_theme_stylebox_override("frame")
	frame.remove_theme_stylebox_override("mask")
	for side in ["left", "top", "right", "bottom"]:
		frame.remove_theme_constant_override("margin_" + side)
	await process_frame
	await process_frame
	check(child.position == Vector2(8, 8) and child.size == Vector2(124, 84), "Default content padding is eight pixels")
	root.remove_child(frame)
	root.add_child(frame)
	await process_frame
	await process_frame
	check(child.get_parent() == frame and child.is_inside_tree(), "Re-entering the tree preserves children")
	frame.queue_free()
	await process_frame
	print("FramedMarginContainer regression: ", "passed" if failures == 0 else "FAILED")
	quit(0 if failures == 0 else 1)
