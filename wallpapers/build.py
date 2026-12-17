import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parent
source = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else root / "Originals"
catalog = root / "catalog.json"

def tool(name):
    path = shutil.which(name)
    if path:
        return path
    local = Path(os.environ.get("LOCALAPPDATA", "")) / "StreamPad" / "Tools" / (name + ".exe")
    if local.is_file():
        return str(local)
    raise SystemExit(f"Install FFmpeg with {name}, or use the tools downloaded by Stream Pad.")

def encode(path, target, width, rate, quality, *extra):
    scale = f"fps={rate},scale='min(iw,{width})':'min(ih,{width*9//16})':force_original_aspect_ratio=decrease:force_divisible_by=2,setsar=1"
    subprocess.run([tool("ffmpeg"), "-nostdin", "-v", "error", "-y", "-protocol_whitelist", "file", "-i", str(path),
                    "-map", "0:v:0", "-an", "-sn", "-dn", "-map_metadata", "-1", "-map_chapters", "-1",
                    "-vf", scale, "-c:v", "libx264", "-preset", "medium", "-crf", str(quality),
                    "-pix_fmt", "yuv420p", "-movflags", "+faststart", *extra, str(target)], check=True)

def digest(path):
    with path.open("rb") as stream:
        h = hashlib.sha256()
        for chunk in iter(lambda: stream.read(1048576), b""):
            h.update(chunk)
        return h.hexdigest()

def convert(path, work):
    full = work / "full.mp4"
    encode(path, full, 1920, 30, 21)
    if full.stat().st_size > 90 * 1024 * 1024:
        raise SystemExit(f"Shorten this wallpaper to fit the 90 MiB limit: {path.name}")
    key = digest(full)
    target = key + ".v.mp4"
    info = subprocess.check_output([tool("ffprobe"), "-v", "error", "-show_streams", "-of", "json", str(full)])
    stream, = json.loads(info)["streams"]
    encode(full, work / "small.mp4", 640, 15, 29, "-t", "8")
    subprocess.run([tool("ffmpeg"), "-v", "error", "-y", "-i", str(full), "-frames:v", "1",
                    "-vf", "thumbnail=10,scale=360:-2", str(work / "thumb.jpg")], check=True)
    if not (work / "thumb.jpg").is_file():
        raise SystemExit("Cannot generate thumbnail for " + path.name)
    (work / "thumb.jpg").replace(root / "thumbs" / (key + ".jpg"))
    (work / "small.mp4").replace(root / "previews" / target)
    full.replace(root / "files" / target)
    return dict(key=target, width=stream["width"], height=stream["height"], size=(root / "files" / target).stat().st_size)

def build():
    if not source.is_dir() or source in [root, root / "files", root / "previews"] or root.is_relative_to(source):
        raise SystemExit("Choose your GIF folder or place files in wallpapers/Originals/<category>/")
    for folder in ("thumbs", "previews", "files"):
        (root / folder).mkdir(exist_ok=True)
    records = {}
    cache = root / ".cache.json"
    known = json.loads(cache.read_text()) if cache.exists() else {}
    with tempfile.TemporaryDirectory(dir=root) as tmp:
        for file in sorted(source.rglob("*")):
            if not file.is_file() or file.suffix.lower() not in (".gif", ".mp4", ".webm", ".mov", ".m4v"):
                continue
            name = file.stem.strip()
            category = file.parent.name.strip() if file.parent != source else "General"
            if any(not s or len(s.encode()) > n or any(ord(c)<32 for c in s) for s,n in [(name,240),(category,128)]):
                raise SystemExit("Shorten or correct the name of " + str(file))
            print(category, "/", name, flush=True)
            fingerprint = digest(file)
            data = known.get(fingerprint)
            if not data or not all((root / folder / leaf).is_file() for folder,leaf in
                [("files",data["key"]),("previews",data["key"]),("thumbs",data["key"][:64]+".jpg")]):
                data = known[fingerprint] = convert(file, Path(tmp))
                cache.write_text(json.dumps(known))
            records.setdefault(data["key"], dict(name=name,category=category,**data))
        if not 1 <= len(records) <= 3000:
            raise SystemExit("Choose between 1 and 3000 unique wallpapers. Existing catalog unchanged.")
        output = Path(tmp) / "catalog.json"
        output.write_text(json.dumps(dict(version=1,items=list(records.values())),ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
        output.replace(catalog)
    print(f"Ready: {len(records)} wallpapers")

if __name__ == "__main__":
    build()
