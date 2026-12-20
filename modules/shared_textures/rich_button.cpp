/**************************************************************************/
/*  rich_button.cpp                                                       */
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

#include "rich_button.h"

#include "core/config/engine.h"
#include "core/object/callable_mp.h"
#include "core/object/class_db.h"
#include "servers/rendering/rendering_server.h"

void RichButton::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_hover_lift", "pixels"), &RichButton::set_hover_lift);
	ClassDB::bind_method(D_METHOD("get_hover_lift"), &RichButton::get_hover_lift);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "hover_lift", PROPERTY_HINT_RANGE, "0,16,1,or_greater,suffix:px"), "set_hover_lift", "get_hover_lift");
}

void RichButton::_update_lift() {
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	const bool raised = is_visible_in_tree() && mouse_inside && !held && !is_disabled() && !is_pressed() && !is_pressing();
	_set_content_offset(raised ? -hover_lift : 0);
}

void RichButton::_set_content_offset(float p_offset) {
	if (content_offset == p_offset) {
		return;
	}
	content_offset = p_offset;
	RenderingServer::get_singleton()->canvas_item_set_transform(content_canvas, Transform2D(0, Vector2(0, p_offset)));
}

RID RichButton::_get_children_canvas_item() const {
	return content_canvas;
}

void RichButton::_mouse_entered() {
	mouse_inside = true;
	_update_lift();
}

void RichButton::_mouse_exited() {
	mouse_inside = false;
	_update_lift();
}

void RichButton::_button_down() {
	held = true;
	_update_lift();
}

void RichButton::_button_up() {
	held = false;
	_update_lift();
}

void RichButton::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			set_process_internal(!Engine::get_singleton()->is_editor_hint());
		} break;
		case NOTIFICATION_INTERNAL_PROCESS: {
			// Also catch disabled changes and silent toggle changes, which emit no state signal.
			if (!is_pressing()) {
				held = false;
			}
			_update_lift();
		} break;
		case NOTIFICATION_EXIT_TREE: {
			mouse_inside = false;
			held = false;
			_set_content_offset(0);
		} break;
	}
}

void RichButton::set_hover_lift(float p_pixels) {
	ERR_FAIL_COND(!Math::is_finite(p_pixels) || p_pixels < 0);
	hover_lift = p_pixels;
	_update_lift();
}
float RichButton::get_hover_lift() const {
	return hover_lift;
}

RichButton::RichButton() {
	RenderingServer *server = RenderingServer::get_singleton();
	content_canvas = server->canvas_item_create();
	server->canvas_item_set_parent(content_canvas, get_canvas_item());
	server->canvas_item_set_visibility_layer(content_canvas, 0xffffffff);
	server->canvas_item_set_use_parent_material(content_canvas, true);
	connect("mouse_entered", callable_mp(this, &RichButton::_mouse_entered));
	connect("mouse_exited", callable_mp(this, &RichButton::_mouse_exited));
	connect("button_down", callable_mp(this, &RichButton::_button_down));
	connect("button_up", callable_mp(this, &RichButton::_button_up));
}

RichButton::~RichButton() {
	RenderingServer::get_singleton()->free_rid(content_canvas);
}
