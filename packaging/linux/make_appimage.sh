#!/usr/bin/env bash
# Builds "Secret of Mana: Easy on the Eyes" as an AppImage on this PC:
#
#   bash packaging/linux/make_appimage.sh
#
# Writes SecretOfMana-EasyOnTheEyes-x86_64.AppImage and its .sha256 into the repository's folder (git ignores both).
# Needs: git, cmake, ninja, python3 with venv, curl; the headers of Vulkan, X11 and ALSA; glslangValidator; llvm-dwarfdump; the engine
# beside this repository, in nativeshvc-som. Everything has to be committed: what is given away is what is on GitHub.
#
# It is compiled by zig's own Clang (one version, into build/release, nothing is installed), against glibc 2.31: so it runs on
# systems from 2020 on, whatever this one has. X11, ALSA and Vulkan are the system's, looked for as the game starts.
#
# None of the game's data goes in: only the program itself is taken, and check_payload.py looks for the ROM's bytes at the end.
set -euo pipefail
cd "$(dirname "$0")/../.."
root=$PWD
engine=$(cd ../nativeshvc-som && pwd)
work=$root/build/release-linux
app=$work/AppDir
out=$root/SecretOfMana-EasyOnTheEyes-x86_64.AppImage
rom=$root/references/"Secret of Mana (USA).sfc"
version=$(cat packaging/linux/VERSION)
id=secret-of-mana-eote
zig_version=0.17.1
stop() { echo "make_appimage.sh: $*" >&2; exit 1; }

if [ "${TRY:-0}" != 1 ]; then
    [ -z "$(git status --porcelain -- native packaging)" ] || stop "there are changes that are not committed (TRY=1 builds all the same)"
    [ -z "$(git -C "$engine" status --porcelain)" ] || stop "nativeshvc-som has changes that are not committed (TRY=1 builds all the same)"
fi
[ -f "$rom" ] || stop "there is no $rom: the last check needs it"
command -v llvm-dwarfdump >/dev/null || stop "there is no llvm-dwarfdump (pacman -S llvm)"
mkdir -p "$work"

# ---- the compiler
if [ ! -x "$work/zig/bin/python" ] || ! "$work/zig/bin/python" -m ziglang version 2>/dev/null | grep -qx "$zig_version"; then
    rm -rf "$work/zig"
    python3 -m venv "$work/zig"
    "$work/zig/bin/python" -m pip install --quiet --disable-pip-version-check "ziglang==$zig_version"
fi
printf '#!/bin/sh\nexec "%s" -m ziglang cc -target x86_64-linux-gnu.2.31 -fno-sanitize=all "$@"\n' "$work/zig/bin/python" > "$work/clang"
chmod +x "$work/clang"

# ---- the game
headers=${HEADERS:-/usr/include}
[ -f "$headers/vulkan/vulkan.h" ] || stop "there are no Vulkan headers in $headers"
mkdir -p native/som/assets              # the build wants the folder; what is in it does not go into the AppImage
cmake -S native/som -B "$work/game" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER="$work/clang" \
    -DNSHVC_ROOT="$engine" -DNSHVC_HOST=linux -DNSHVC_RENDER=vulkan -DNSHVC_VULKAN_INCLUDE="$headers" \
    -DNET_DWARFDUMP="$(command -v llvm-dwarfdump)" \
    -DCMAKE_C_FLAGS="-ffile-prefix-map=$root=. -ffile-prefix-map=$engine=nativeshvc" > "$work/cmake.txt"
cmake --build "$work/game"

# ---- the maker of the data
python3 native/som/tools/lists.py "$work/lists.c"
walkers=$(find native/som/tools/convert -name '*.c' ! -name main.c | sort)
"$work/clang" -std=gnu11 -O2 -s -ffile-prefix-map="$root"=. -Inative/som/tools/convert -Inative/som/setup \
    $walkers "$work/lists.c" native/som/setup/md5.c packaging/linux/make_data.c -o "$work/som-data"

# ---- what goes in
rm -rf "$app"
mkdir -p "$app/usr/bin" "$app/usr/share/$id" "$app/usr/share/doc/$id"
"$work/zig/bin/python" -m ziglang objcopy --strip-all "$work/game/som" "$app/usr/bin/$id" 2>/dev/null || strip -o "$app/usr/bin/$id" "$work/game/som"
cp "$work/som-data" "$app/usr/bin/"
cp "$work/game/icon.argb" "$app/usr/share/$id/"
cp packaging/linux/AppRun "$app/AppRun"
cp packaging/linux/$id.desktop "$app/"
echo "X-AppImage-Version=$version" >> "$app/$id.desktop"
cp "$work/game/icon.png" "$app/$id.png"
ln -s $id.png "$app/.DirIcon"
cp LICENSE "$app/usr/share/doc/$id/LICENSE-tools-CC0.txt"
cp "$engine/LICENSE" "$app/usr/share/doc/$id/LICENSE-nativeshvc-AGPL-3.0.txt"
cp "$engine/NOTICE" "$app/usr/share/doc/$id/NOTICE-nativeshvc.txt"
cat > "$app/usr/share/doc/$id/SOURCE.txt" <<EOF
Secret of Mana: Easy on the Eyes $version. The complete source of what is in this AppImage:

  the game     https://github.com/gabbycat4/SecretOfMana-EasyOnTheEyes   $(git rev-parse HEAD)
  the engine   https://github.com/gabbycat4/nativeshvc                   $(git -C "$engine" rev-parse HEAD)

It is built by packaging/linux/make_appimage.sh. The engine is under the GNU Affero General Public License 3.0.
None of the game's data is in here: it is made of the player's own cartridge.
EOF
chmod -R u+rwX,go+rX,go-w "$app"
chmod 755 "$app/AppRun" "$app/usr/bin/"*

# ---- the proofs
"$work/som-data" "$rom" "$work/game.dat"
[ ! -f native/som/assets/game.dat ] || cmp "$work/game.dat" native/som/assets/game.dat || echo "(the game.dat of the developer's build was made of more ROMs, or by an older converter)"
python3 release/check_payload.py --data "$rom" "$work/game.dat" --in "$app"
rm -f "$work/game.dat"
[ -z "$(find "$app" -type f \( -iname '*.sfc' -o -iname '*.smc' -o -iname '*.sav' -o -iname '*.dat' -o -iname '*.log' \))" ] || stop "there is a file in it that must not be"
if grep -rlaF -e "$HOME/" "$app"; then stop "those name this PC's folders"; fi

# ---- the AppImage
tool=$work/appimagetool
if [ ! -x "$tool" ]; then
    curl -fsSL -o "$tool" https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
    chmod +x "$tool"
fi
rm -f "$out"
ARCH=x86_64 "$tool" --appimage-extract-and-run --no-appstream "$app" "$out"
(cd "$root" && sha256sum "$(basename "$out")" > "$(basename "$out").sha256")
echo
echo "Built $(basename "$out"), version $version: $(($(stat -c %s "$out") / 1024 / 1024)) MB"
