"""Restore, build, and run a project using the fork's bundled Godot packages."""

import argparse
import json
import os
import subprocess
import tempfile
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path
from xml.sax.saxutils import escape

PACKAGES = (
    "Carsillas.Godot.NET.Sdk",
    "Carsillas.GodotSharp",
    "Carsillas.GodotSharpEditor",
    "Carsillas.Godot.SourceGenerators",
)
OFFICIAL_PACKAGES = {"Godot.NET.Sdk", "GodotSharp", "GodotSharpEditor", "Godot.SourceGenerators"}


def run(command, directory, env):
    print("Running:", " ".join(map(str, command)), flush=True)
    result = subprocess.run(command, cwd=directory, env=env, capture_output=True, text=True, timeout=300)
    print(result.stdout, end="", flush=True)
    print(result.stderr, end="", flush=True)
    result.check_returncode()
    return result.stdout + result.stderr


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--godot-output-dir", required=True, type=Path)
    parser.add_argument("--godot-binary", required=True, type=Path)
    args = parser.parse_args()
    output = args.godot_output_dir.resolve()
    binary = args.godot_binary.resolve()
    root = Path(__file__).resolve().parents[3]
    versions = ET.parse(root / "modules/mono/SdkPackageVersions.props").getroot()
    version = versions.findtext("PropertyGroup/PackageVersion_Godot_NET_Sdk")
    assert version, "Missing generated SDK package version"
    assert versions.findtext("PropertyGroup/GodotPackageFloat64") == "true", "Test requires double-precision packages"
    feed = output / "GodotSharp/Tools/nupkgs"
    for name in PACKAGES:
        with zipfile.ZipFile(feed / f"{name}.{version}.nupkg") as archive:
            nuspec = ET.fromstring(archive.read(next(p for p in archive.namelist() if p.endswith(".nuspec"))))
            ns = {"n": nuspec.tag.split("}")[0].removeprefix("{")}
            assert nuspec.findtext("n:metadata/n:id", namespaces=ns) == name
            for dependency in nuspec.findall(".//n:dependency", ns):
                assert dependency.attrib["id"] not in OFFICIAL_PACKAGES, dependency.attrib
            if name == "Carsillas.Godot.SourceGenerators":
                assert f"build/{name}.props" in archive.namelist(), "Generator props must match the package ID"

    # Keep the temporary project and its isolated package cache under the build output.
    with tempfile.TemporaryDirectory(prefix="fork-package-smoke-", dir=output) as temporary:
        project = Path(temporary).resolve()
        assert project.parent == output
        (project / "Smoke.csproj").write_text(
            f"""<Project Sdk="Carsillas.Godot.NET.Sdk/{version}">
  <PropertyGroup>
    <TargetFramework>net10.0</TargetFramework>
    <EnableDynamicLoading>true</EnableDynamicLoading>
  </PropertyGroup>
</Project>
""",
            encoding="utf-8",
        )
        (project / "NuGet.Config").write_text(
            f'''<configuration>
  <packageSources>
    <clear />
    <add key="fork" value="{escape(feed.as_posix())}" />
    <add key="nuget.org" value="https://api.nuget.org/v3/index.json" />
  </packageSources>
  <packageSourceMapping>
    <clear />
    <packageSource key="fork"><package pattern="Carsillas.*" /></packageSource>
    <packageSource key="nuget.org"><package pattern="*" /></packageSource>
  </packageSourceMapping>
</configuration>
''',
            encoding="utf-8",
        )
        (project / "project.godot").write_text(
            'config_version=5\n[application]\nconfig/name="Smoke"\nrun/main_scene="res://Smoke.tscn"\n',
            encoding="utf-8",
        )
        (project / "Smoke.tscn").write_text(
            "[gd_scene load_steps=2 format=3]\n"
            '[ext_resource type="Script" path="res://Smoke.cs" id="1"]\n'
            '[node name="Smoke" type="Node"]\nscript = ExtResource("1")\n',
            encoding="utf-8",
        )
        (project / "Smoke.cs").write_text(
            """using System;
using Godot;

public partial class Smoke : Node
{
    [Export] public int ProbeCount { get; set; } = 7;

    public override async void _Ready()
    {
        // This constructor requires the fork SDK's double-precision default.
        var vector = new Vector2(1.25d, 2.5d);
        if (vector.X != 1.25d) throw new Exception("Incorrect vector precision");
        bool exported = false;
        foreach (var property in GetPropertyList())
            if (property["name"].AsString() == "ProbeCount") exported = true;
        Set(PropertyName.ProbeCount, 42);
        if (!exported || ProbeCount != 42) throw new Exception("Exported property bindings failed");
        new RichButton().Free();
        new ItemIconDisplay().Free();
        new FramedMarginContainer().Free();
        var parent = new Node3D();
        var target = new Node3D();
        AddChild(parent);
        parent.AddChild(target);
        int changes = 0;
        Vector3 observedPosition = default;
        void Observe()
        {
            changes++;
            observedPosition = target.Position;
        }
        target.LocalTransformChanged += Observe;
        target.Position = Vector3.One;
        if (changes != 0) throw new Exception("Local transform signal requires opt-in");
        target.SetNotifyLocalTransform(true);
        target.Position = Vector3.Right;
        if (changes != 1 || observedPosition != Vector3.Right)
            throw new Exception("Local transform signal did not expose the updated position");
        target.Rotation = new Vector3(0, 0.5, 0);
        target.Scale = Vector3.One * 2;
        parent.Position = Vector3.Up;
        if (changes != 3) throw new Exception("Local transform signal must include local rotation and scale only");
        target.SetNotifyLocalTransform(false);
        target.Position = Vector3.Zero;
        if (changes != 3) throw new Exception("Local transform signal did not stop after opt-out");
        target.LocalTransformChanged -= Observe;
        parent.QueueFree();
        var body = new RigidBody3D();
        body.AddChild(new CollisionShape3D { Shape = new BoxShape3D() });
        AddChild(body);
        body.SetNotifyLocalTransform(true);
        bool sawPhysicsMotion = false;
        body.LocalTransformChanged += () => sawPhysicsMotion |= body.Position.Y < 0;
        for (int frame = 0; frame < 30 && !sawPhysicsMotion; frame++)
            await ToSignal(GetTree(), SceneTree.SignalName.PhysicsFrame);
        if (!sawPhysicsMotion)
        {
            GD.PushError("Local transform signal missed simulated rigid body motion");
            GetTree().Quit(1);
            return;
        }
        GD.Print("Fork .NET package smoke: passed");
        GetTree().Quit();
    }
}
""",
            encoding="utf-8",
        )
        env = os.environ.copy()
        env["NUGET_PACKAGES"] = str(project / "packages")
        for configuration in ("Debug", "ExportRelease"):
            run(["dotnet", "build", "Smoke.csproj", "--configuration", configuration], project, env)
            assets = json.loads((project / ".godot/mono/temp/obj/project.assets.json").read_text(encoding="utf-8"))
            libraries = {p.split("/")[0] for p in assets["libraries"]}
            assert not libraries.intersection(OFFICIAL_PACKAGES), libraries
            assert {"Carsillas.GodotSharp", "Carsillas.Godot.SourceGenerators"}.issubset(libraries), libraries
            assert ("Carsillas.GodotSharpEditor" in libraries) == (configuration == "Debug"), libraries
            if configuration == "Debug":
                result = run([str(binary), "--headless", "--path", str(project)], project, env)
                assert "Fork .NET package smoke: passed" in result and "ERROR:" not in result, result
    print("Fork NuGet package validation: passed")


if __name__ == "__main__":
    main()
