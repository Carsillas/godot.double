# Shared sounds

`SharedSound` is a native `AudioStream` backed by audio embedded in the engine.
Use **New SharedSound** in any AudioStream field, expand it, and select **Asset**.
Folders become submenus. Search returns a flat list matching the entire relative
path, case-insensitively. **Clear** removes the selection. **Play/Stop** auditions
the selected sound in the editor.

Copy `.wav`, `.ogg` (Vorbis), or `.mp3` files into `assets/`, including subfolders.
Use letters, digits, underscores, and hyphens in names, with lowercase extensions.
Build matching editor and export templates. SCons generates the embedded header
and `embedded_sounds.gen.json`; neither is edited or committed. There is no
manifest version or legacy identity scheme. Paths are IDs: replacing a file at
the same path preserves references, while renaming changes its ID.

Each resource is a small wrapper. Loaded audio data is cached per path until
engine shutdown; independent playbacks have independent voices and cursors.
Opening a menu does not load every sound. Selecting or auditioning a sound loads
it. Original encoded bytes are embedded once; codec loading can allocate decoded
data. WAV loader defaults apply, without project import settings. MP3 and Vorbis
require their codec modules (enabled in normal builds). Ogg Opus is not supported.

The included `examples/confirm.wav`, `.ogg`, and `.mp3` are a short synthesized
confirmation tone in each supported format. Compressed copies were generated
from the WAV using FFmpeg.
Games contain only the resource selection, with no copy of the source audio.

```gdscript
var sound := SharedSound.new()
sound.asset = "examples/confirm.wav"
$AudioStreamPlayer.stream = sound
$AudioStreamPlayer.play()
```

```csharp
var sound = new SharedSound { Asset = "examples/confirm.wav" };
GetNode<AudioStreamPlayer>("AudioStreamPlayer").Stream = sound;
```

SharedSound is compatible with any AudioStream property, including RichButton's
sound fields once that feature branch is layered on this one. Stock Godot cannot
load SharedSound resources. `module_shared_sounds_enabled=no` omits the module.

Verification from the repository root:

```sh
python -m unittest discover -s modules/shared_sounds/tests -p "test_*.py"
bin/godot.windows.editor.double.x86_64.console.exe --headless --path modules/shared_sounds/tests/smoke --script test_shared_sound.gd
bin/godot.windows.editor.double.x86_64.console.exe --headless --editor --path modules/shared_sounds/tests/picker --quit-after 300
```
