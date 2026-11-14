/**************************************************************************/
/*  framed_margin_container.cpp                                           */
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

#include "framed_margin_container.h"

#include "core/object/callable_mp.h"
#include "core/object/class_db.h"
#include "scene/resources/style_box.h"
#include "scene/theme/theme_db.h"
#include "servers/rendering/rendering_server.h"

static bool style_has_image(const Ref<StyleBox> &p_style) {
	if (p_style.is_null() || Object::cast_to<StyleBoxEmpty>(p_style.ptr())) {
		return false;
	}
	Ref<StyleBoxTexture> texture_style = p_style;
	if (texture_style.is_valid()) {
		return texture_style->get_texture().is_valid() && texture_style->get_texture()->get_width() > 0 && texture_style->get_texture()->get_height() > 0;
	}
	return true;
}

void FramedMarginContainer::_bind_methods() {
	BIND_THEME_ITEM(Theme::DATA_TYPE_COLOR, FramedMarginContainer, background_color);
	BIND_THEME_ITEM(Theme::DATA_TYPE_STYLEBOX, FramedMarginContainer, frame);
	BIND_THEME_ITEM(Theme::DATA_TYPE_STYLEBOX, FramedMarginContainer, mask);
}

RID FramedMarginContainer::_get_children_canvas_item() const {
	return mask_canvas;
}

void FramedMarginContainer::_style_changed() {
	queue_redraw();
	update_minimum_size();
	update_configuration_warnings();
}

Size2 FramedMarginContainer::get_minimum_size() const {
	Size2 minimum = MarginContainer::get_minimum_size();
	for (const Ref<StyleBox> &style : { theme_cache.frame, theme_cache.mask }) {
		if (style_has_image(style)) {
			Ref<StyleBoxTexture> texture_style = style;
			if (texture_style.is_valid()) {
				minimum = minimum.max(Size2(texture_style->get_texture_margin(SIDE_LEFT) + texture_style->get_texture_margin(SIDE_RIGHT), texture_style->get_texture_margin(SIDE_TOP) + texture_style->get_texture_margin(SIDE_BOTTOM)));
			} else {
				minimum = minimum.max(style->get_minimum_size());
			}
		}
	}
	return minimum;
}

void FramedMarginContainer::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_THEME_CHANGED: {
			_style_changed();
		} break;
		case NOTIFICATION_RESIZED: {
			queue_redraw();
		} break;
		case NOTIFICATION_DRAW: {
			RenderingServer *server = RenderingServer::get_singleton();
			server->canvas_item_clear(mask_canvas);
			const bool masking = style_has_image(theme_cache.mask);
			server->canvas_item_set_canvas_group_mode(mask_canvas, masking ? RSE::CANVAS_GROUP_MODE_CLIP_ONLY : RSE::CANVAS_GROUP_MODE_DISABLED);
			const Rect2 rect(Point2(), get_size());
			server->canvas_item_clear(background_canvas);
			server->canvas_item_add_rect(background_canvas, rect, theme_cache.background_color);
			if (masking) {
				theme_cache.mask->draw(mask_canvas, rect);
			}
			if (style_has_image(theme_cache.frame)) {
				theme_cache.frame->draw(get_canvas_item(), rect);
			}
		} break;
	}
}

PackedStringArray FramedMarginContainer::get_configuration_warnings() const {
	PackedStringArray warnings = MarginContainer::get_configuration_warnings();
	if (get_clip_children_mode() != CLIP_CHILDREN_DISABLED) {
		warnings.push_back(RTR("Use Mask Style for texture clipping; enabling Clip Children as well would nest canvas clipping groups."));
	}
	if (style_has_image(theme_cache.mask)) {
		for (CanvasItem *parent = get_parent_item(); parent; parent = parent->get_parent_item()) {
			const FramedMarginContainer *framed = Object::cast_to<FramedMarginContainer>(parent);
			if (parent->get_clip_children_mode() != CLIP_CHILDREN_DISABLED || parent->is_class("CanvasGroup") || (framed && style_has_image(framed->theme_cache.mask))) {
				warnings.push_back(RTR("Nested canvas clipping groups are not supported. Avoid placing this texture mask inside another texture mask or CanvasGroup."));
				break;
			}
		}
	}
	return warnings;
}

FramedMarginContainer::FramedMarginContainer() {
	RenderingServer *server = RenderingServer::get_singleton();
	mask_canvas = server->canvas_item_create();
	server->canvas_item_set_parent(mask_canvas, get_canvas_item());
	server->canvas_item_set_visibility_layer(mask_canvas, 0xffffffff);
	// The masked subtree renders first; this control's frame renders over it.
	server->canvas_item_set_draw_behind_parent(mask_canvas, true);
	// Keep the background inside the mask, behind all authored children.
	background_canvas = server->canvas_item_create();
	server->canvas_item_set_parent(background_canvas, mask_canvas);
	server->canvas_item_set_visibility_layer(background_canvas, 0xffffffff);
	server->canvas_item_set_draw_index(background_canvas, -1);
}

FramedMarginContainer::~FramedMarginContainer() {
	RenderingServer::get_singleton()->free_rid(background_canvas);
	RenderingServer::get_singleton()->free_rid(mask_canvas);
}
