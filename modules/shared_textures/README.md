# Shared textures

`SharedTexture` is a native `Texture2D` resource for game assets embedded in this
engine fork. It works with `TextureRect`, `Sprite2D`, `StyleBoxTexture`, materials,
and other properties accepting a `Texture2D`. It does not change the editor theme.

SharedTexture follows Godot's normal filtering rules: canvas nodes inherit or
specify their texture filter, and 3D materials control their own sampling. No
mipmaps are generated.

## Try the preview project

With a compiled editor from this branch, open
`modules/shared_textures/examples/demo/project.godot`. The sample scene shows
scaled and tiled copies of an embedded texture. Select either preview node and
expand **Texture** in the Inspector to try the **Asset** dropdown, or press F6
to run the scene. The project contains no source images and requires no C#.

For a Windows double-precision editor built in this checkout, run from the
repository root:

```powershell
.\bin\godot.windows.editor.double.x86_64.exe --editor --path modules/shared_textures/examples/demo
```

## Default game UI theme

The fork uses the styles from `theme/PossessionsTheme.tres` as its default game
theme. This build input was copied from the game's theme with all font resources
and font assignments removed. No game font is included in the engine. Standard
Godot fonts remain in use; games can supply fonts through their own theme or
`gui/theme/custom_font` project setting.

The theme's image dependencies are embedded through SharedTexture under `assets/`.
Button normal, hovered, and pressed styles use the skill-tree Reset/Apply textures
under `assets/button/`, with the same eight-pixel nine-slice margins. RichButton
inherits these styles. Disabled and focus styles retain the engine defaults.
Its styleboxes, colors, font sizes, and margins are compiled into native resources
before the module builds. Unspecified controls keep their standard Godot styles.
Project themes and per-control overrides retain their normal precedence. The
editor uses its own theme with the normal engine fallback; edited game scenes
and running games use the Possessions defaults. The project manager is unchanged.

Open `examples/demo/theme_preview.tscn` in the fork editor and press F6 to see the
controls without assigning any Theme resource. To change the built-in styles,
edit `theme/PossessionsTheme.tres` and rebuild the editor and export templates.
The theme compiler supports the texture styleboxes and literal values used by
this theme, and rejects unsupported resource types, including fonts.

## FramedMarginContainer

Use `FramedMarginContainer` to combine a margin container, nine-patch frame, and
alpha mask. Add content as normal direct children. Its `frame` and `mask` theme
styleboxes default to the shared `framed_margin_container/frame.png` and `mask.png`
images, with eight-pixel patch margins on every side. Content padding also defaults
to eight pixels. Both the frame and mask have center drawing enabled.

Customize them in **Theme Overrides > Styles > frame / mask**, or in a Theme
resource, using StyleBoxTexture for independent textures, regions, patch margins,
and stretch modes. StyleBoxEmpty disables either layer. No per-node frame or
mask resource properties are needed.

The inherited MarginContainer theme constants still determine content layout.
They are independent of nine-patch margins. The mask clips rendering only, and
the frame draws in the foreground. An empty mask style disables masking; an empty frame style removes the border. No scene-tree content wrapper or reparenting is
needed, so existing paths and scene ownership remain normal.

Godot's canvas-group restrictions still apply: nested texture masks/CanvasGroups
are unsupported, and top-level canvas items or separate CanvasLayers bypass the
mask. Input hit testing remains rectangular. Keep normal child Z ordering when
content must remain below the frame.

Open `examples/demo/framed_preview.tscn` and press F6 for a scrollable preview
using the skill-tree frame and mask images. The headless layout/serialization
regression is `tests/smoke/test_framed_margin.gd`; the GPU pixel regression is
`tests/smoke/test_framed_margin_render.gd` (run without `--headless`).

### CanvasItem integration

This feature adds the protected C++ hook `CanvasItem::_get_children_canvas_item()`
and uses it in `CanvasItem::_enter_canvas()` when attaching a child to its rendering
parent. The default returns `get_canvas_item()`, preserving the upstream behavior
for classes that do not override it. It is not a script-facing API.

FramedMarginContainer returns its internal mask canvas instead. Its rendering
hierarchy is:

```text
Container canvas ? draws the foreground frame
??? Mask canvas ? clips background and content; drawn behind the container
    ??? Background canvas
    ??? Authored children's canvases
```

The scene tree still has authored children directly under FramedMarginContainer.
Their node paths, ownership, and MarginContainer layout require no wrapper node.
The render-only canvases are owned and freed by the container.

Using the container's inherited Clip Children property would use the container's
own drawing commands as the clipping shape. `_draw()` records commands on that
same canvas item; drawing the frame last does not schedule it after the children.
Separating the mask and foreground frame into distinct canvas items keeps the
frame outside the mask.

The hook is queried when children enter the canvas, not on every draw. Overrides
must supply a stable, valid RID with an identity transform beneath the container's
canvas, and account for rendering inheritance, including materials, on the inserted
item. Changing the returned RID does not automatically reattach existing children.
Top-level canvas items and separate CanvasLayers retain their usual independent
attachment behavior.

## RichButton

`RichButton` inherits the usual Button text, icon, theme, focus, toggle, and input
behavior. Its Inspector exposes optional mouse-enter, mouse-exit, button-down,
and button-up AudioStreams, plus a sound bus and volume. Sounds are silent in the
editor and when disabled. Internal players are created only for assigned sounds.

Hovering lifts its complete rendering (including ordinary canvas children) by one
local pixel. Pressing, toggling on, disabling, or exiting returns it to rest.
`hover_lift` changes the distance; zero disables the lift. Button layout and input
hitboxes stay fixed, and child positions are not rewritten. Top-level canvas
children do not inherit the effect. This feature reserves Control's visual-only
offset-transform position, enabled flag, and visual-only setting; do not use those
same settings for a separate animation. Child controls should use the usual mouse
filter settings for the input behavior you want (the example label ignores input).

Use normal Button theme styleboxes to style it. A StyleBoxTexture can use a
SharedTexture, and its current button state is rendered at the appropriate offset.
The preview scene includes a RichButton and a child label. Run it with F6 to try it.

## Add an image

1. Copy the image into `modules/shared_textures/assets/`. Subfolders are supported.
2. Use letters, digits, underscores, and hyphens in names. Extensions must be
   lowercase: `.png`, `.svg`, `.jpg`, `.jpeg`, or `.webp`.
3. Rebuild the editor and export templates with the same asset folder. The
   Possessions GitHub Actions workflow does this automatically for its selected
   branch. Regenerate C# bindings when first adding this module, as that workflow
   already does; changing only images does not change the C# API.

No manual manifest entry or C++ edit is required when adding an image. Images are embedded as their original bytes
and decoded on first selection. SVGs use their intrinsic size at scale 1.0; use
self-contained SVGs with explicit dimensions. The build must enable the relevant
image decoder (the normal engine configuration includes all supported formats).

The menu displays each image's relative path, such as `ui/buttons/confirm.png`.
The manifest uses these relative paths directly as IDs. Unsupported files such as `.import`
sidecars are ignored. Only put
assets you intend to distribute in this folder: they ship in both editor and game
binaries, whether or not a particular game uses them.

## Select a texture in a game

Create **New SharedTexture** in a texture resource field, then expand the resource
and open **Asset**. The searchable menu shows folders as nested submenus and each
image with a thumbnail. Choose **Clear** to remove the selection. The outer
resource menu remains the normal Godot resource menu.

Save the resource as `.tres` to reuse it across nodes. The saved ID is the relative
asset path, for example `examples/checker.svg`. The Inspector only exposes the
picker; there is no text field for entering paths. Replacing or editing an image
at the same path preserves references. Moving or renaming an image changes its ID.

Search matches a case-insensitive substring of the entire relative path. While
searching, matching images are shown as a flat list with thumbnails and their full
paths. Clear the search to restore the folder view. **Clear** removes the selected
asset and supports the Inspector's normal undo/redo behavior.

## Asset manifest

SCons generates `embedded_textures.gen.json` alongside the embedded C++ header
before compiling the module. It is a build output, ignored by Git, and is never
manually edited or committed. Adding or removing images updates it automatically.
You can also run
`python modules/shared_textures/texture_manifest.py` before building. IDs are paths,
so regeneration or replacing an image at the same path does not change its ID.
The manifest is a generated catalog of the current image paths; it contains no
format version, compatibility aliases, or records for deleted images.

Full-size textures are decoded on selection and cached by ID until engine
shutdown. Multiple resources with the same ID share one GPU texture. The editor
creates separate small thumbnails without populating that full-size GPU cache;
opening a menu can temporarily decode images on the CPU.

GDScript:

```gdscript
var texture := SharedTexture.new()
texture.asset = "examples/checker.svg"
$TextureRect.texture = texture
print(SharedTexture.get_available_assets())
```

C# with the matching fork-generated GodotSharp assemblies:

```csharp
var texture = new SharedTexture { Asset = "examples/checker.svg" };
GetNode<TextureRect>("TextureRect").Texture = texture;
GD.Print(SharedTexture.GetAvailableAssets());
```

Games must use this fork's export templates; stock Godot does not know the
`SharedTexture` resource type. Embedding is a distribution convenience, not asset
encryption. To omit this feature entirely, build with
`module_shared_textures_enabled=no`.

## Verification

From the repository root, run the build-generator tests:

```sh
python -m unittest discover -s modules/shared_textures/tests -p "test_*.py"
```

The runtime smoke test checks selection, decoding, shared GPU resources,
Inspector hints, change notifications, clearing, missing assets, and `.tres`
serialization. Run it with an editor built from this branch:

```sh
bin/godot.windows.editor.double.x86_64.mono.console.exe --headless --path modules/shared_textures/tests/smoke --script test_shared_texture.gd
```

The editor regression project checks folder search, thumbnails, and native keyboard
activation of Clear, then exits automatically:

```sh
bin/godot.windows.editor.double.x86_64.mono.console.exe --headless --editor --path modules/shared_textures/tests/picker --quit-after 300
```

Filtering has a GPU pixel regression verifying that TextureRect, StyleBoxTexture,
and raw polygon draws honor both linear and nearest node settings.
Run this without `--headless`, using Compatibility or Forward+:

```sh
bin/godot.windows.editor.double.x86_64.mono.console.exe --rendering-method gl_compatibility --path modules/shared_textures/tests/smoke --script test_shared_texture_filter.gd
```

## ItemIconDisplay

`ItemIconDisplay` is a native Control for item icons and stack counts. Set `texture` (including SharedTexture) and `count` in the Inspector or from C#/GDScript. Counts appear only above one. The icon fits the control while preserving its aspect ratio.

Theme items configure minimum icon size, count offsets, and the count font/color/outline, and an optional `icon_background` StyleBox. The default icon minimum is 40 pixels, with a 20-pixel count font and 5-pixel outline. Fonts remain game/theme resources. The internal TextureRect and count Label are hidden from the normal scene tree, and mouse input passes through to enclosing controls.

Open `examples/demo/item_icon_preview.tscn` to try the native properties and theme overrides. Inventory logic and the existing game's C# factories remain separate.
