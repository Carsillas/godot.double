/**************************************************************************/
/*  item_icon_display.cpp                                                 */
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

#include "item_icon_display.h"

#include "core/object/callable_mp.h"
#include "core/object/class_db.h"
#include "scene/theme/theme_db.h"

void ItemIconDisplay::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_texture", "texture"), &ItemIconDisplay::set_texture);
	ClassDB::bind_method(D_METHOD("get_texture"), &ItemIconDisplay::get_texture);
	ClassDB::bind_method(D_METHOD("set_count", "count"), &ItemIconDisplay::set_count);
	ClassDB::bind_method(D_METHOD("get_count"), &ItemIconDisplay::get_count);

	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "texture", PROPERTY_HINT_RESOURCE_TYPE, "Texture2D"), "set_texture", "get_texture");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "count", PROPERTY_HINT_RANGE, "0,4294967295,1,or_greater"), "set_count", "get_count");
	BIND_THEME_ITEM(Theme::DATA_TYPE_CONSTANT, ItemIconDisplay, icon_size);
	BIND_THEME_ITEM(Theme::DATA_TYPE_CONSTANT, ItemIconDisplay, count_offset_x);
	BIND_THEME_ITEM(Theme::DATA_TYPE_CONSTANT, ItemIconDisplay, count_offset_y);
	BIND_THEME_ITEM(Theme::DATA_TYPE_CONSTANT, ItemIconDisplay, count_outline_size);
	BIND_THEME_ITEM(Theme::DATA_TYPE_FONT_SIZE, ItemIconDisplay, count_font_size);
	BIND_THEME_ITEM(Theme::DATA_TYPE_COLOR, ItemIconDisplay, count_color);
	BIND_THEME_ITEM(Theme::DATA_TYPE_COLOR, ItemIconDisplay, count_outline_color);
	BIND_THEME_ITEM(Theme::DATA_TYPE_FONT, ItemIconDisplay, count_font);
	BIND_THEME_ITEM(Theme::DATA_TYPE_STYLEBOX, ItemIconDisplay, icon_background);
}

void ItemIconDisplay::set_texture(const Ref<Texture2D> &p_texture) {
	icon->set_texture(p_texture);
}

Ref<Texture2D> ItemIconDisplay::get_texture() const {
	return icon->get_texture();
}

void ItemIconDisplay::set_count(int64_t p_count) {
	ERR_FAIL_COND_MSG(p_count < 0, "Item count cannot be negative.");
	if (count == p_count) {
		return;
	}
	count = p_count;
	count_label->set_text(itos(count));
	count_label->set_visible(count > 1);
	_update_layout();
}

int64_t ItemIconDisplay::get_count() const {
	return count;
}

Size2 ItemIconDisplay::get_minimum_size() const {
	const real_t side = MAX(0, theme_cache.icon_size);
	return Size2(side, side);
}

void ItemIconDisplay::_update_layout() {
	const Rect2 icon_rect(Point2(), get_size());
	icon->set_rect(icon_rect);
	const Vector2 count_inset(theme_cache.count_offset_x, theme_cache.count_offset_y);
	const real_t count_height = count_label->get_minimum_size().y;
	count_label->set_rect(Rect2(icon_rect.position + Point2(0, icon_rect.size.y - count_height) - count_inset,
			Size2(icon_rect.size.x, count_height)));
}

void ItemIconDisplay::_update_theme() {
	count_label->begin_bulk_theme_override();
	count_label->add_theme_font_override("font", theme_cache.count_font);
	count_label->add_theme_font_size_override("font_size", theme_cache.count_font_size);
	count_label->add_theme_color_override("font_color", theme_cache.count_color);
	count_label->add_theme_color_override("font_outline_color", theme_cache.count_outline_color);
	count_label->add_theme_constant_override("outline_size", theme_cache.count_outline_size);
	count_label->end_bulk_theme_override();
	update_minimum_size();
	_update_layout();
	queue_redraw();
}

void ItemIconDisplay::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_THEME_CHANGED: {
			_update_theme();
		} break;
		case NOTIFICATION_LAYOUT_DIRECTION_CHANGED: {
			// Children resolve their inherited direction after this notification.
			callable_mp(this, &ItemIconDisplay::_update_layout).call_deferred();
			queue_redraw();
		} break;
		case NOTIFICATION_RESIZED: {
			_update_layout();
			queue_redraw();
		} break;
		case NOTIFICATION_DRAW: {
			if (theme_cache.icon_background.is_valid()) {
				theme_cache.icon_background->draw(get_canvas_item(), Rect2(Point2(), get_size()));
			}
		} break;
	}
}

ItemIconDisplay::ItemIconDisplay() {
	set_mouse_filter(MOUSE_FILTER_IGNORE);
	icon = memnew(TextureRect);
	icon->set_name("Icon");
	icon->set_mouse_filter(MOUSE_FILTER_IGNORE);
	icon->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
	icon->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
	add_child(icon, false, INTERNAL_MODE_FRONT);

	count_label = memnew(Label);
	count_label->set_name("Count");
	count_label->set_mouse_filter(MOUSE_FILTER_IGNORE);
	count_label->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_RIGHT);
	count_label->set_vertical_alignment(VERTICAL_ALIGNMENT_BOTTOM);
	count_label->set_clip_text(true);
	count_label->hide();
	add_child(count_label, false, INTERNAL_MODE_FRONT);
}
