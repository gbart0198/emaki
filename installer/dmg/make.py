# Only for whoever changes how the disk image looks: writes installer/dmg/DS_Store and back.tiff, which build-mac.sh uses.
#   sh build-mac.sh; uv run --with dmgbuild python installer/dmg/make.py
import dmgbuild, os, shutil, subprocess, tempfile
d = os.path.dirname(os.path.abspath(__file__)); t = tempfile.mkdtemp()
subprocess.run(["sips", "-s", "format", "png", d + "/back.svg", "--out", t + "/back@2x.png"], check=True, stdout=subprocess.DEVNULL)
subprocess.run(["sips", "-z", "400", "640", t + "/back@2x.png", "--out", t + "/back.png"], check=True, stdout=subprocess.DEVNULL)
subprocess.run(["tiffutil", "-cathidpicheck", t + "/back.png", t + "/back@2x.png", "-out", d + "/back.tiff"], check=True)
dmgbuild.build_dmg(t + "/look.dmg", "Emaki", settings={
    "files": [(d + "/../../dist/Emaki.app", "Emaki.app")], "symlinks": {"Applications": "/Applications"},
    "background": d + "/back.tiff", "icon_size": 112, "text_size": 13, "window_rect": ((240, 200), (640, 428)),
    "icon_locations": {"Emaki.app": (176, 190), "Applications": (464, 190)}})
m = t + "/m"; os.mkdir(m)
subprocess.run(["hdiutil", "attach", "-quiet", "-readonly", "-nobrowse", "-mountpoint", m, t + "/look.dmg"], check=True)
print(os.listdir(m)); shutil.copy(m + "/.DS_Store", d + "/DS_Store")
subprocess.run(["hdiutil", "detach", "-quiet", m], check=True); shutil.rmtree(t)
